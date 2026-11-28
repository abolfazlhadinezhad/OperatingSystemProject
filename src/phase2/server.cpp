#include "common/runtime.hpp"
#include "common/logger.hpp"
#include "common/net.hpp"
#include "common/protocol.hpp"
#include "common/tables.hpp"
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <vector>

namespace library {
namespace {
void serve(int fd, UsersTable& users, BooksTable& books, const Config& config, const std::string& correlation) {
    Fd client(fd);
    try {
        auto line = receive_line(client.get()); auto request = parse_request(line);
        log_event("HANDLER_THREAD", "REQUEST_RECEIVED", correlation + " operation=" + request.operation);
        if (config.hold_ms) pause_interruptibly(config.hold_ms / 1000.0);
        auto response = execute(request, users, books);
        send_line(client.get(), response);
        log_event("HANDLER_THREAD", "REQUEST_COMPLETE", correlation + " operation=" + request.operation + " result=" + response);
    } catch (const std::exception& e) { log_event("HANDLER_THREAD", "PEER_ERROR", correlation + " " + e.what()); }
}
}
int run_library(const Config& config, int ready_fd, int control_fd) {
    install_signals(); auto external = listen_tcp(config.port);
    UsersTable users; BooksTable books;
    std::atomic<bool> stopping{false}; std::atomic<unsigned long> sequence{0}; std::atomic<bool> failed{false};
    std::mutex capacity_mutex; int active = 0;
    std::vector<std::thread> workers;
    auto join = [&] { stopping = true; for (auto& thread : workers) if (thread.joinable()) thread.join(); };
    try {
        for (int index = 0; index < config.handlers; ++index) workers.emplace_back([&, index] {
            try {
                log_event("HANDLER_THREAD", "THREAD_START", "worker=" + std::to_string(index));
                while (!stopping && !interrupted) {
                    if (!readable(external.fd.get(), 50)) continue;
                    auto client = accept_tcp(external.fd.get()); if (client.get() < 0) continue;
                    auto correlation = "request=" + std::to_string(++sequence);
                    {
                        std::lock_guard<std::mutex> guard(capacity_mutex); ++active;
                        log_event("LIBRARY", "HANDLER_START", correlation + " active=" + std::to_string(active));
                        if (active == config.handlers) log_event("LIBRARY", "CAPACITY_FULL", "active=" + std::to_string(active));
                    }
                    serve(client.release(), users, books, config, correlation);
                    {
                        std::lock_guard<std::mutex> guard(capacity_mutex); --active;
                        log_event("LIBRARY", "HANDLER_STOP", correlation + " active=" + std::to_string(active));
                    }
                }
                log_event("HANDLER_THREAD", "THREAD_STOP", "worker=" + std::to_string(index));
            } catch (...) { failed = true; stopping = true; }
        });
        log_event("LIBRARY", "START", "architecture=threads workers=" + std::to_string(config.handlers));
        announce_ready(ready_fd, external.port); ::close(ready_fd);
        while (!interrupted && !stopping) if (readable(control_fd, 50)) break;
    } catch (...) { join(); throw; }
    join(); log_event("LIBRARY", "ALL_JOINED", "threads=" + std::to_string(workers.size()));
    log_event("LIBRARY", "STOP"); return failed ? 1 : 0;
}
}
