#include "common/runtime.hpp"
#include "common/logger.hpp"
#include "common/net.hpp"
#include "common/protocol.hpp"
#include "common/tables.hpp"
#include <mutex>
#include <poll.h>
#include <thread>
#include <vector>

namespace library {
void handle_request(int fd, const Config&, unsigned short, unsigned short) {
    Fd client(fd);
    try {
        auto line = receive_line(client.get()); auto request = parse_request(line);
        log_event("HANDLER_THREAD", "REQUEST_RECEIVED", "operation=" + request.operation);
        // Tables live in this Library Process; execute() uses independent RW locks.
        static UsersTable users; static BooksTable books;
        auto response = execute(request, users, books);
        send_line(client.get(), response);
        log_event("HANDLER_THREAD", "REQUEST_COMPLETE", "operation=" + request.operation + " result=" + response);
    } catch (const std::exception& e) { log_event("HANDLER_THREAD", "ERROR", e.what()); }
}
int run_library(const Config& config, int ready_fd, int control_fd) {
    install_signals(); auto external = listen_tcp(config.port);
    log_event("LIBRARY", "START", "pid=" + std::to_string(::getpid()) + " architecture=threads");
    announce_ready(ready_fd, external.port); ::close(ready_fd);
    std::vector<std::thread> handlers; bool stopping = false;
    while (!interrupted && !stopping) {
        pollfd fds[2]{{external.fd.get(), POLLIN, 0}, {control_fd, POLLIN, 0}};
        int rc = ::poll(fds, 2, 100);
        if (rc < 0 && errno == EINTR) continue;
        if (rc < 0) throw std::runtime_error("library poll failed");
        if (fds[1].revents & (POLLIN | POLLHUP | POLLERR)) { stopping = true; continue; }
        if (static_cast<int>(handlers.size()) < config.handlers) {
            for (;;) {
                if (static_cast<int>(handlers.size()) >= config.handlers) break;
                auto client = accept_tcp(external.fd.get()); if (client.get() < 0) break;
                const int fd = client.release();
                handlers.emplace_back([fd, config] { handle_request(fd, config); });
            }
        }
        // Join completed threads only after requests are done; handler capacity is bounded by joinable slots.
        // A short request deadline keeps shutdown and capacity deterministic.
        if (handlers.size() == static_cast<std::size_t>(config.handlers)) {
            for (auto& thread : handlers) if (thread.joinable()) thread.join();
            handlers.clear();
        }
    }
    for (auto& thread : handlers) if (thread.joinable()) thread.join();
    log_event("LIBRARY", "STOP", "threads_joined"); return 0;
}
}
