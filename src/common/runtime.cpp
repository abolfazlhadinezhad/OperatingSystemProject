#include "common/runtime.hpp"
#include "common/logger.hpp"
#include "common/net.hpp"
#include "common/protocol.hpp"
#include <algorithm>
#include <chrono>
#include <cerrno>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace library {
volatile std::sig_atomic_t interrupted = 0;
namespace {
void signal_handler(int) { interrupted = 1; }
int numeric(const std::string& s, int max) {
    std::size_t n = 0; int value = std::stoi(s, &n);
    if (n != s.size() || value < 0 || value > max) throw std::runtime_error("numeric option out of range: " + s);
    return value;
}
Config parse(int argc, char** argv, int phase) {
    Config c; c.phase = phase;
    for (int i = 1; i < argc; ++i) {
        std::string key = argv[i];
        if (key == "--verbose") { c.verbose = true; continue; }
        if (key == "--server-only") { c.server_only = true; continue; }
        if (i + 1 == argc) throw std::runtime_error("missing argument for " + key);
        std::string value = argv[++i];
        if (key == "--scenario-dir") c.scenario_dir = value;
        else if (key == "--log-file") c.log_file = value;
        else if (key == "--ready-file") c.ready_file = value;
        else if (key == "--port") c.port = static_cast<unsigned short>(numeric(value, 65535));
        else if (key == "--user-port") c.user_port = static_cast<unsigned short>(numeric(value, 65535));
        else if (key == "--book-port") c.book_port = static_cast<unsigned short>(numeric(value, 65535));
        else if (key == "--handlers") c.handlers = numeric(value, 128);
        else if (key == "--test-hold-ms") c.hold_ms = numeric(value, 1000);
        else throw std::runtime_error("unknown option: " + key);
    }
    if (c.handlers < 1 || (phase == 1 && c.handlers != 3)) throw std::runtime_error("Phase 1 requires 3 handlers; Phase 2 permits 1..128");
    return c;
}
void pipe_pair(Fd& read, Fd& write) {
    int fds[2]; if (::pipe2(fds, O_CLOEXEC) < 0) throw std::runtime_error("pipe2 failed");
    read.reset(fds[0]); write.reset(fds[1]);
}
}
void install_signals() {
    struct sigaction action{}; action.sa_handler = signal_handler; ::sigemptyset(&action.sa_mask);
    if (::sigaction(SIGINT, &action, nullptr) || ::sigaction(SIGTERM, &action, nullptr)) throw std::runtime_error("sigaction failed");
    struct sigaction ignore{}; ignore.sa_handler = SIG_IGN; ::sigemptyset(&ignore.sa_mask);
    if (::sigaction(SIGPIPE, &ignore, nullptr)) throw std::runtime_error("sigaction SIGPIPE failed");
}
pid_t fork_child() {
    auto parent = ::getpid(); auto pid = ::fork();
    if (pid < 0) throw std::runtime_error("fork failed");
    if (pid == 0) {
        interrupted = 0;
        // Linux/WSL safeguard: terminate if the owning parent disappears unexpectedly.
        if (::prctl(PR_SET_PDEATHSIG, SIGTERM) < 0 || ::getppid() != parent) ::_exit(1);
    }
    return pid;
}
bool wait_child(pid_t pid) {
    int status = 0; pid_t rc;
    do { rc = ::waitpid(pid, &status, 0); } while (rc < 0 && errno == EINTR);
    return rc == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
void pause_interruptibly(double seconds) {
    auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
    while (!interrupted && std::chrono::steady_clock::now() < end) {
        auto left = end - std::chrono::steady_clock::now();
        std::this_thread::sleep_for(std::min(left, decltype(left)(std::chrono::milliseconds(20))));
    }
}
void announce_ready(int fd, unsigned short port) {
    auto msg = std::to_string(port) + "\n";
    ssize_t n; do { n = ::write(fd, msg.data(), msg.size()); } while (n < 0 && errno == EINTR);
    if (n != static_cast<ssize_t>(msg.size())) throw std::runtime_error("readiness pipe failed");
}
int application_main(int argc, char** argv, int phase) {
    pid_t server = -1; std::vector<pid_t> children; Fd control_write;
    Config c;
    try {
        for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--help") {
            std::cout << "Concurrent Library Phase " << phase << "\n--scenario-dir DIR --log-file FILE --port PORT (0=dynamic) --verbose\n--handlers N (Phase 2 only, default 3) --user-port PORT --book-port PORT (Phase 1, default dynamic)\n--server-only --ready-file FILE (integration tools) --test-hold-ms 0..1000 (default 0)\n"; return 0;
        }
        c = parse(argc, argv, phase); install_signals();
        std::vector<std::filesystem::path> paths; std::set<std::string> names;
        if (!c.server_only) {
            for (const auto& entry : std::filesystem::directory_iterator(c.scenario_dir)) if (entry.is_regular_file() && entry.path().extension() == ".txt") {
                auto name = entry.path().stem().string();
                if (!valid_name(name) || !names.insert(name).second) throw std::runtime_error("invalid or duplicate scenario filename");
                paths.push_back(entry.path());
            }
            if (paths.empty()) throw std::runtime_error("scenario directory has no .txt client files");
            std::sort(paths.begin(), paths.end());
        }
        auto log_parent = std::filesystem::path(c.log_file).parent_path();
        if (!log_parent.empty()) std::filesystem::create_directories(log_parent);
        { std::ofstream log(c.log_file, std::ios::trunc); if (!log) throw std::runtime_error("cannot initialize log"); }
        configure_log(c.log_file, phase, c.verbose);
        log_event("CREATOR", "START", "clients=" + std::to_string(paths.size()));
        Fd ready_read, ready_write, control_read; pipe_pair(ready_read, ready_write); pipe_pair(control_read, control_write);
        const auto start = std::chrono::steady_clock::now();
        server = fork_child();
        if (server == 0) {
            ready_read.reset(); control_write.reset();
            int result = 1;
            try { result = run_library(c, ready_write.get(), control_read.get()); }
            catch (const std::exception& e) { try { log_event("LIBRARY", "ERROR", e.what()); } catch (...) {} }
            ::_exit(result);
        }
        ready_write.reset(); control_read.reset();
        if (!readable(ready_read.get(), 10000)) throw std::runtime_error("server readiness timeout");
        char buffer[32]{}; auto bytes = ::read(ready_read.get(), buffer, sizeof(buffer) - 1);
        if (bytes <= 0) throw std::runtime_error("server failed before readiness; inspect log");
        c.port = static_cast<unsigned short>(numeric(tokens(buffer).at(0), 65535)); ready_read.reset();
        if (!c.ready_file.empty()) {
            std::ofstream ready(c.ready_file + ".tmp"); ready << c.port << ' ' << server << ' ' << ::getpid() << '\n'; ready.close();
            std::filesystem::rename(c.ready_file + ".tmp", c.ready_file);
        }
        std::cout << "Phase " << phase << " | Creator PID: " << ::getpid() << " | Scenario: " << c.scenario_dir
                  << "\nClients: " << paths.size() << " | Server: 127.0.0.1:" << c.port << " | Handler capacity: " << c.handlers << "\nLog: " << c.log_file << std::endl;
        if (!c.server_only) {
            if (phase == 1) for (const auto& path : paths) {
                pid_t pid = fork_child();
                if (pid == 0) { control_write.reset(); int rc = 1; try { rc = run_client(path, c.port); } catch (...) {} ::_exit(rc); }
                children.push_back(pid);
            }
            else {
                pid_t pid = fork_child();
                if (pid == 0) { control_write.reset(); int rc = 1; try { rc = run_clients_threaded(paths, c.port); } catch (...) {} ::_exit(rc); }
                children.push_back(pid);
            }
        }
        int failures = 0;
        while (c.server_only || !children.empty()) {
            if (interrupted) { for (auto pid : children) ::kill(pid, SIGTERM); break; }
            int status = 0; pid_t done = ::waitpid(-1, &status, WNOHANG);
            if (done == server) { server = -1; throw std::runtime_error("library terminated unexpectedly"); }
            if (done > 0) {
                children.erase(std::remove(children.begin(), children.end(), done), children.end());
                if (!WIFEXITED(status) || WEXITSTATUS(status)) ++failures;
            } else pause_interruptibly(0.01);
        }
        for (auto pid : children) if (!wait_child(pid)) ++failures;
        children.clear(); control_write.reset();
        bool server_ok = wait_child(server); server = -1;
        if (!server_ok) ++failures;
        log_event("CREATOR", "STOP", "child_failures=" + std::to_string(failures));
        int total = 0, success = 0, unexpected = 0;
        std::ifstream log(c.log_file);
        for (std::string line; std::getline(log, line);) {
            if (line.find(" REQUEST_COMPLETE ") != std::string::npos) { ++total; if (line.find("result=success") != std::string::npos) ++success; }
            if (line.find("[CLIENT] ERROR ") != std::string::npos || line.find("[LIBRARY] ERROR ") != std::string::npos) ++unexpected;
        }
        auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        std::cout << "Total clients: " << paths.size() << " | Total requests: " << total << " | Successful requests: " << success
                  << " | Expected failures: " << total - success << " | Unexpected failures: " << unexpected
                  << "\nDuration: " << seconds << " s | Shutdown: " << (failures ? "FAILED" : "clean") << " | Log: " << c.log_file << std::endl;
        if (!c.ready_file.empty()) std::filesystem::remove(c.ready_file);
        return failures || unexpected ? 1 : interrupted ? 130 : 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        for (auto pid : children) ::kill(pid, SIGTERM);
        control_write.reset();
        if (server > 0) { ::kill(server, SIGTERM); wait_child(server); }
        for (auto pid : children) wait_child(pid);
        if (!c.ready_file.empty()) { std::error_code ignored; std::filesystem::remove(c.ready_file, ignored); }
        return 1;
    }
}
}
