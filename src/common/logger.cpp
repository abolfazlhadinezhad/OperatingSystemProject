#include "common/logger.hpp"
#include "common/net.hpp"
#include <chrono>
#include <ctime>
#include <fcntl.h>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <sys/file.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <cerrno>

namespace library {
namespace {
std::string log_path;
int project_phase = 0;
bool echo_events = false;
std::mutex log_mutex; // Fork occurs only from single-threaded processes; never while locked.
std::string sanitize(std::string text) { for (char& c : text) if (c == '\r' || c == '\n' || static_cast<unsigned char>(c) < 32) c = ' '; return text; }
}
void configure_log(std::string path, int phase, bool verbose) { log_path = std::move(path); project_phase = phase; echo_events = verbose; }
void log_event(const std::string& component, const std::string& event, const std::string& details) {
    std::lock_guard<std::mutex> thread_guard(log_mutex);
    const auto now = std::chrono::system_clock::now();
    auto secs = std::chrono::system_clock::to_time_t(now); std::tm tm{}; ::localtime_r(&secs, &tm);
    auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    std::ostringstream out;
    out << '[' << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << millis
        << "] [PHASE" << project_phase << "] [PID=" << ::getpid() << "] [PPID=" << ::getppid()
        << "] [TID=" << ::syscall(SYS_gettid) << "] [" << component << "] " << event << ' ' << sanitize(details) << '\n';
    const auto line = out.str();
    // A fresh open per entry avoids inherited open-file-description flock ownership.
    Fd file(::open(log_path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644));
    if (file.get() < 0) throw std::runtime_error("cannot open log file");
    while (::flock(file.get(), LOCK_EX) < 0) if (errno != EINTR) throw std::runtime_error("flock failed");
    std::size_t offset = 0;
    while (offset < line.size()) {
        ssize_t n = ::write(file.get(), line.data() + offset, line.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) throw std::runtime_error("log write failed");
        offset += static_cast<std::size_t>(n);
    }
    // Closing the independently opened descriptor releases the process lock even on exceptions.
    if (echo_events && (event == "RESULT" || event == "ERROR")) std::cout << line << std::flush;
}
}
