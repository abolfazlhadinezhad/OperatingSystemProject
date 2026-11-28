#include "common/runtime.hpp"
#include "common/logger.hpp"
#include "common/net.hpp"
#include "common/protocol.hpp"
#include "common/tables.hpp"
#include <chrono>
#include <poll.h>
#include <sys/wait.h>
#include <thread>
#include <vector>

namespace library {
namespace {
void service_loop(int listener, bool users, const std::string& log_name) {
    UsersTable user_table; BooksTable book_table;
    log_event(log_name, "START", "pid=" + std::to_string(::getpid()));
    install_signals();
    while (!interrupted) {
        if (!readable(listener, 100)) continue;
        auto client = accept_tcp(listener); if (client.get() < 0) continue;
        try {
            auto request_line = receive_line(client.get());
            auto request = parse_request(request_line);
            std::string response = "failure";
            if (users) {
                if (request.operation == "register_user" && request.valid) response = user_table.register_user(request.user);
                else if (request_line.rfind("auth ", 0) == 0) {
                    auto internal = tokens(request_line);
                    if (internal.size() == 2 && valid_id(internal[1])) response = user_table.authenticate(internal[1]) ? "success" : "failure";
                }
            } else if (request.valid) {
                if (request.operation == "register_book") response = book_table.register_book(request.title);
                else if (request.operation == "lend_book") response = book_table.lend(request.user, request.title);
                else if (request.operation == "return_book") response = book_table.give_back(request.user, request.title);
            }
            send_line(client.get(), response);
        } catch (const std::exception& e) { log_event(log_name, "ERROR", e.what()); }
    }
    log_event(log_name, "STOP");
}
std::string call_service(unsigned short port, const std::string& request) { return transact(port, request); }
}
void handle_request(int fd, const Config& config, unsigned short user_port, unsigned short book_port) {
    Fd client(fd);
    try {
        const auto request_line = receive_line(client.get());
        auto request = parse_request(request_line); std::string response = "failure";
        log_event("HANDLER", "REQUEST_RECEIVED", "operation=" + request.operation);
        if (config.hold_ms) pause_interruptibly(config.hold_ms / 1000.0);
        if (request.valid && request.operation == "register_user") response = call_service(user_port, request_line);
        else if (request.valid && request.operation == "register_book") response = call_service(book_port, request_line);
        else if (request.valid && (request.operation == "lend_book" || request.operation == "return_book")) {
            auto auth = call_service(user_port, "auth " + request.user);
            if (auth == "success") response = call_service(book_port, request_line);
        }
        send_line(client.get(), response);
        log_event("HANDLER", "REQUEST_COMPLETE", "operation=" + request.operation + " result=" + response);
    } catch (const std::exception& e) { log_event("HANDLER", "PEER_ERROR", e.what()); }
}
int run_library(const Config& config, int ready_fd, int control_fd) {
    install_signals();
    auto external = listen_tcp(config.port);
    auto users_listener = listen_tcp(config.user_port);
    auto books_listener = listen_tcp(config.book_port);
    pid_t user_pid = fork_child();
    if (user_pid == 0) { ::close(ready_fd); ::close(control_fd); ::close(external.fd.get()); ::close(books_listener.fd.get()); service_loop(users_listener.fd.get(), true, "USER_SERVICE"); ::_exit(0); }
    pid_t book_pid = fork_child();
    if (book_pid == 0) { ::close(ready_fd); ::close(control_fd); ::close(external.fd.get()); ::close(users_listener.fd.get()); service_loop(books_listener.fd.get(), false, "BOOK_SERVICE"); ::_exit(0); }
    users_listener.fd.reset(); books_listener.fd.reset();
    log_event("LIBRARY", "START", "pid=" + std::to_string(::getpid()) + " user_service=" + std::to_string(user_pid) + " book_service=" + std::to_string(book_pid));
    announce_ready(ready_fd, external.port); ::close(ready_fd);
    std::vector<pid_t> handlers; bool stopping = false;
    while (!interrupted && !stopping) {
        // Stop polling an already readable listener when full: queued connections
        // otherwise cause a busy loop while waiting for a handler to exit.
        int listener_fd = handlers.size() >= 3 ? -1 : external.fd.get();
        pollfd fds[2]{{listener_fd, POLLIN, 0}, {control_fd, POLLIN, 0}};
        int rc = ::poll(fds, 2, 10);
        if (rc < 0 && errno == EINTR) continue;
        if (rc < 0) throw std::runtime_error("library poll failed");
        if (fds[1].revents & (POLLIN | POLLHUP | POLLERR)) { stopping = true; continue; }
        for (;;) {
            if (static_cast<int>(handlers.size()) >= config.handlers) break;
            auto client = accept_tcp(external.fd.get()); if (client.get() < 0) break;
            pid_t pid = fork_child();
            if (pid == 0) {
                external.fd.reset(); ::close(control_fd);
                int rc_child = 0; try { handle_request(client.release(), config, users_listener.port, books_listener.port); } catch (...) { rc_child = 1; }
                ::_exit(rc_child);
            }
            handlers.push_back(pid); client.reset();
            log_event("LIBRARY", "HANDLER_START", "request=" + std::to_string(pid) + " active=" + std::to_string(handlers.size()));
            if (handlers.size() == 3) log_event("LIBRARY", "CAPACITY_FULL", "active=3");
        }
        for (auto it = handlers.begin(); it != handlers.end();) {
            int status = 0; pid_t done = ::waitpid(*it, &status, WNOHANG);
            if (done == *it) {
                auto pid = *it; it = handlers.erase(it);
                log_event("LIBRARY", "HANDLER_STOP", "request=" + std::to_string(pid) + " active=" + std::to_string(handlers.size()));
            } else ++it;
        }
    }
    for (auto pid : handlers) ::kill(pid, SIGTERM);
    for (auto pid : handlers) wait_child(pid);
    ::kill(user_pid, SIGTERM); ::kill(book_pid, SIGTERM); wait_child(user_pid); wait_child(book_pid);
    log_event("LIBRARY", "STOP", "handlers_reaped=" + std::to_string(handlers.size()));
    return 0;
}
}
