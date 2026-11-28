#pragma once
#include "common/protocol.hpp"
#include "common/rw_lock.hpp"
#include <unordered_map>
#include <mutex>
namespace library {
class UsersTable {
    RWLock lock_{"USERS"};
    std::unordered_map<std::string, std::string> users_;
    std::unordered_map<std::string, std::string> names_;
    unsigned long long next_ = 1;
public:
    std::string register_user(const std::string& name);
    bool authenticate(const std::string& id);
};
struct Book { bool available = true; std::string borrower; };
class BooksTable {
    RWLock lock_{"BOOKS"};
    std::unordered_map<std::string, Book> books_;
public:
    std::string register_book(const std::string& title);
    std::string lend(const std::string& id, const std::string& title);
    std::string give_back(const std::string& id, const std::string& title);
    bool available(const std::string& title);
};
std::string execute(const Request& r, UsersTable& users, BooksTable& books);
}
