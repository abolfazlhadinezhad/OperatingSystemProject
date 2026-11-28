#include "common/logger.hpp"
#include "common/tables.hpp"
#include <cassert>
#include <filesystem>
#include <thread>
#include <vector>

int main() {
    std::filesystem::create_directories("/tmp/library-rw-test");
    library::configure_log("/tmp/library-rw-test/rw.log", 2, false);
    library::UsersTable users; library::BooksTable books;
    auto id_response = users.register_user("rw_user");
    auto id = library::tokens(id_response).at(1);
    assert(books.register_book("rw_book") == "success");
    std::vector<std::thread> contenders;
    std::vector<std::string> results(12);
    for (std::size_t i = 0; i < results.size(); ++i) contenders.emplace_back([&, i] {
        assert(users.authenticate(id)); results[i] = books.lend(id, "rw_book");
    });
    for (auto& thread : contenders) thread.join();
    int success = 0; for (const auto& result : results) if (result == "success") ++success;
    assert(success == 1);
    assert(books.give_back(id, "rw_book") == "success");
    assert(books.lend(id, "rw_book") == "success");
    return 0;
}
