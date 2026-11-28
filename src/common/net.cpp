#include "common/net.hpp"
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <stdexcept>
#include <sys/socket.h>
#include <unistd.h>

namespace library {
namespace {
using Clock = std::chrono::steady_clock;
[[noreturn]] void fail(const char* what) { throw std::runtime_error(std::string(what) + ": " + std::strerror(errno)); }
void wait_io(int fd, short events, Clock::time_point deadline) {
    for (;;) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
        if (left <= 0) throw std::runtime_error("socket deadline exceeded");
        pollfd p{fd, events, 0};
        int rc = ::poll(&p, 1, static_cast<int>(left));
        if (rc < 0 && errno == EINTR) continue;
        if (rc < 0) fail("poll");
        if (rc == 0) throw std::runtime_error("socket deadline exceeded");
        if (p.revents & POLLNVAL) throw std::runtime_error("invalid socket");
        return; // recv/send reports EOF or socket errors, including POLLHUP.
    }
}
}
Fd::~Fd() { reset(); }
void Fd::reset(int fd) { if (fd_ >= 0) ::close(fd_); fd_ = fd; }
Fd& Fd::operator=(Fd&& other) noexcept { if (this != &other) reset(other.release()); return *this; }
void make_nonblocking(int fd) {
    int flags = ::fcntl(fd, F_GETFL);
    if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) fail("fcntl");
}
Listener listen_tcp(unsigned short port) {
    Fd fd(::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0));
    if (fd.get() < 0) fail("socket");
    int yes = 1;
    if (::setsockopt(fd.get(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) fail("setsockopt");
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::bind(fd.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) fail("bind");
    if (::listen(fd.get(), 512) < 0) fail("listen");
    socklen_t size = sizeof(addr);
    if (::getsockname(fd.get(), reinterpret_cast<sockaddr*>(&addr), &size) < 0) fail("getsockname");
    make_nonblocking(fd.get());
    return {std::move(fd), ntohs(addr.sin_port)};
}
Fd connect_tcp(unsigned short port, int timeout_ms) {
    Fd fd(::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0));
    if (fd.get() < 0) fail("socket");
    make_nonblocking(fd.get());
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_port = htons(port); addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (::connect(fd.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        if (errno != EINPROGRESS) fail("connect");
        wait_io(fd.get(), POLLOUT, Clock::now() + std::chrono::milliseconds(timeout_ms));
        int error = 0; socklen_t size = sizeof(error);
        if (::getsockopt(fd.get(), SOL_SOCKET, SO_ERROR, &error, &size) < 0) fail("getsockopt");
        if (error) { errno = error; fail("connect"); }
    }
    return fd;
}
Fd accept_tcp(int listener) {
    int fd = ::accept4(listener, nullptr, nullptr, SOCK_CLOEXEC | SOCK_NONBLOCK);
    if (fd < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) fail("accept");
    return Fd(fd);
}
bool readable(int fd, int timeout_ms) {
    pollfd p{fd, POLLIN, 0};
    int rc = ::poll(&p, 1, timeout_ms);
    if (rc < 0 && errno != EINTR) fail("poll");
    return rc > 0;
}
void send_line(int fd, const std::string& line, int timeout_ms) {
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeout_ms);
    const std::string framed = line + '\n';
    std::size_t offset = 0;
    while (offset < framed.size()) {
        wait_io(fd, POLLOUT, deadline);
        ssize_t n = ::send(fd, framed.data() + offset, framed.size() - offset, MSG_NOSIGNAL);
        if (n < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) continue;
        if (n <= 0) fail("send");
        offset += static_cast<std::size_t>(n);
    }
}
std::string receive_line(int fd, int timeout_ms) {
    const auto deadline = Clock::now() + std::chrono::milliseconds(timeout_ms);
    std::string line;
    while (line.size() <= 1024) {
        wait_io(fd, POLLIN, deadline);
        char ch = 0;
        ssize_t n = ::recv(fd, &ch, 1, 0);
        if (n < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) continue;
        if (n < 0) fail("recv");
        if (n == 0) throw std::runtime_error("peer disconnected before newline");
        if (ch == '\n') { if (!line.empty() && line.back() == '\r') line.pop_back(); return line; }
        if (ch == '\0') throw std::runtime_error("NUL in message");
        line += ch;
    }
    throw std::runtime_error("message exceeds 1024 bytes");
}
std::string transact(unsigned short port, const std::string& request) {
    auto fd = connect_tcp(port); send_line(fd.get(), request); return receive_line(fd.get());
}
}
