#pragma once
#include <csignal>
#include <filesystem>
#include <string>
#include <vector>
#include <sys/types.h>
namespace library {
struct Config {
    int phase = 1, handlers = 3, hold_ms = 0;
    unsigned short port = 8080, user_port = 0, book_port = 0;
    bool verbose = false, server_only = false;
    std::string scenario_dir = "scenarios/basic", log_file = "logs/library.log", ready_file;
};
extern volatile std::sig_atomic_t interrupted;
void install_signals();
pid_t fork_child();
bool wait_child(pid_t pid);
void pause_interruptibly(double seconds);
void announce_ready(int fd, unsigned short port);
int run_client(const std::filesystem::path& path, unsigned short port);
int run_clients_threaded(const std::vector<std::filesystem::path>& paths, unsigned short port);
int run_library(const Config& config, int ready_fd, int control_fd);
void handle_request(int fd, const Config& config, unsigned short user_port = 0, unsigned short book_port = 0);
int application_main(int argc, char** argv, int phase);
}
