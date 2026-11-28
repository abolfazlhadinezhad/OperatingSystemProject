#include "common/runtime.hpp"
#include "common/logger.hpp"
#include "common/net.hpp"
#include "common/protocol.hpp"
#include <atomic>
#include <chrono>
#include <fstream>
#include <thread>

namespace library {
int run_client(const std::filesystem::path& path, unsigned short port) {
    const auto name = path.stem().string(); std::string id = "0";
    log_event("CLIENT", "START", "client=" + name);
    std::ifstream in(path); int errors = 0, number = 0;
    if (!in) { log_event("CLIENT", "ERROR", "cannot open " + path.filename().string()); return 1; }
    for (std::string line; !interrupted && std::getline(in, line);) {
        ++number;
        try {
            auto c = parse_command(line);
            if (c.skip) continue;
            if (c.operation == "Sleep") { pause_interruptibly(c.seconds); continue; }
            std::string request;
            if (c.operation == "Register") request = "register_user " + name;
            if (c.operation == "Register_book") request = "register_book " + c.argument;
            if (c.operation == "Lend") request = "lend_book " + id + " " + c.argument;
            if (c.operation == "Return") request = "return_book " + id + " " + c.argument;
            const auto start = std::chrono::steady_clock::now();
            auto response = transact(port, request);
            const auto parts = tokens(response);
            bool success = !parts.empty() && parts[0] == "success";
            if (response != "failure" && !(success && ((c.operation == "Register" && parts.size() == 2 && valid_id(parts[1])) || (c.operation != "Register" && parts.size() == 1)))) throw std::runtime_error("invalid server response");
            if (success && c.operation == "Register") id = parts[1];
            auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
            log_event("CLIENT", "RESULT", "client=" + name + " line=" + std::to_string(number) + " operation=" + request + " response=" + response + " latency_us=" + std::to_string(us));
        } catch (const std::exception& e) { ++errors; log_event("CLIENT", "ERROR", "client=" + name + " line=" + std::to_string(number) + " " + e.what()); }
    }
    log_event("CLIENT", "STOP", "client=" + name + " errors=" + std::to_string(errors));
    return errors ? 1 : 0;
}
int run_clients_threaded(const std::vector<std::filesystem::path>& paths, unsigned short port) {
    std::atomic<int> errors{0}; std::vector<std::thread> threads;
    try {
        for (const auto& path : paths) threads.emplace_back([&, path] {
            try { log_event("CLIENT_THREAD", "START", "client=" + path.stem().string()); errors += run_client(path, port); log_event("CLIENT_THREAD", "STOP"); }
            catch (...) { ++errors; }
        });
    } catch (...) { for (auto& t : threads) t.join(); throw; }
    for (auto& t : threads) t.join();
    log_event("CLIENT_MANAGER", "ALL_JOINED", "threads=" + std::to_string(threads.size()));
    return errors ? 1 : 0;
}
}
