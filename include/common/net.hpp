#pragma once
#include <string>
#include <utility>

namespace library {
class Fd {
    int fd_ = -1;
public:
    explicit Fd(int fd = -1) : fd_(fd) {}
    ~Fd();
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    Fd(Fd&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}
    Fd& operator=(Fd&& other) noexcept;
    int get() const { return fd_; }
    int release() { return std::exchange(fd_, -1); }
    void reset(int fd = -1);
};
struct Listener { Fd fd; unsigned short port; };
Listener listen_tcp(unsigned short port);
Fd connect_tcp(unsigned short port, int timeout_ms = 3000);
Fd accept_tcp(int listener);
void send_line(int fd, const std::string& line, int timeout_ms = 3000);
std::string receive_line(int fd, int timeout_ms = 3000);
std::string transact(unsigned short port, const std::string& request);
bool readable(int fd, int timeout_ms);
void make_nonblocking(int fd);
}
