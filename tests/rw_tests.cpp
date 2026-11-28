#include "common/logger.hpp"
#include "common/tables.hpp"
#include <atomic>
#include <condition_variable>
#include <filesystem>
#include <future>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
using namespace std::chrono_literals;
void check(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
int main() {
    library::configure_log("/tmp/library-rw-test.log", 2, false);
    library::RWLock lock("RW_TEST");
    std::mutex gate; std::condition_variable cv; int entered = 0; bool release = false;
    auto reader = [&] {
        std::shared_lock<library::RWLock> guard(lock);
        std::unique_lock<std::mutex> g(gate); ++entered; cv.notify_all(); cv.wait(g, [&] { return release; });
    };
    std::thread a(reader), b(reader);
    {
        std::unique_lock<std::mutex> g(gate);
        check(cv.wait_for(g, 2s, [&] { return entered == 2; }), "readers did not overlap");
    }
    std::promise<void> writer_started;
    auto writer = std::async(std::launch::async, [&] { writer_started.set_value(); std::unique_lock<library::RWLock> guard(lock); });
    writer_started.get_future().wait();
    check(writer.wait_for(50ms) == std::future_status::timeout, "writer entered while readers hold lock");
    { std::lock_guard<std::mutex> g(gate); release = true; cv.notify_all(); }
    a.join(); b.join(); writer.get();
    {
        std::unique_lock<library::RWLock> guard(lock);
        std::promise<void> started;
        auto blocked = std::async(std::launch::async, [&] { started.set_value(); std::shared_lock<library::RWLock> r(lock); });
        started.get_future().wait();
        check(blocked.wait_for(50ms) == std::future_status::timeout, "reader entered during exclusive writer");
        guard.unlock(); blocked.get();
    }
    std::atomic<int> readers{0}, writers{0}, violations{0}; std::vector<std::thread> workers;
    for (int i = 0; i < 12; ++i) workers.emplace_back([&, i] {
        for (int j = 0; j < 60; ++j) {
            if (i % 3) { std::shared_lock<library::RWLock> g(lock); ++readers; if (writers != 0) ++violations; std::this_thread::yield(); --readers; }
            else { std::unique_lock<library::RWLock> g(lock); if (++writers != 1 || readers != 0) ++violations; std::this_thread::yield(); --writers; }
        }
    });
    for (auto& t : workers) t.join();
    check(violations == 0, "read/write exclusion violated");
    library::UsersTable users; library::BooksTable books;
    auto id = library::tokens(users.register_user("rw_user")).at(1);
    check(books.register_book("rw_book") == "success", "book registration failed");
    workers.clear(); std::vector<std::string> results(12);
    std::promise<void> start; auto ready = start.get_future().share();
    for (std::size_t i = 0; i < results.size(); ++i) workers.emplace_back([&, i] { ready.wait(); results[i] = books.lend(id, "rw_book"); });
    start.set_value(); for (auto& t : workers) t.join();
    int success = 0; for (const auto& result : results) if (result == "success") ++success;
    check(success == 1, "atomic lend did not produce one winner");
    check(books.give_back(id, "rw_book") == "success", "return failed");
    check(books.lend(id, "rw_book") == "success", "relend failed");
    std::cout << "PASS: concurrent readers, blocked writer, blocked reader, writer exclusion, atomic lending\n";
}
