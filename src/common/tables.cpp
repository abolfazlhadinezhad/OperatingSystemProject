#include "common/tables.hpp"
namespace library {
std::string UsersTable::register_user(const std::string& name) {
    if (!valid_name(name)) return "failure";
    std::unique_lock<RWLock> guard(lock_);
    if (names_.count(name)) return "failure";
    auto id = std::to_string(next_++);
    // Roll back the first insertion if allocation of the second map entry fails.
    users_.emplace(id, name);
    try { names_.emplace(name, id); } catch (...) { users_.erase(id); throw; }
    return "success " + id;
}
bool UsersTable::authenticate(const std::string& id) {
    std::shared_lock<RWLock> guard(lock_);
    bool found = users_.count(id) != 0;
    log_event("USERS", "AUTHENTICATE", "user=" + id + " result=" + (found ? "success" : "failure"));
    return found;
}
std::string BooksTable::register_book(const std::string& title) {
    if (!valid_name(title)) return "failure";
    std::unique_lock<RWLock> guard(lock_);
    return books_.emplace(title, Book{}).second ? "success" : "failure";
}
std::string BooksTable::lend(const std::string& id, const std::string& title) {
    std::unique_lock<RWLock> guard(lock_);
    auto it = books_.find(title);
    if (it == books_.end() || !it->second.available) return "failure";
    // Check and update stay inside one exclusive critical section.
    it->second.borrower = id; it->second.available = false;
    return "success";
}
std::string BooksTable::give_back(const std::string& id, const std::string& title) {
    std::unique_lock<RWLock> guard(lock_);
    auto it = books_.find(title);
    if (it == books_.end() || it->second.available || it->second.borrower != id) return "failure";
    it->second.borrower.clear(); it->second.available = true;
    return "success";
}
bool BooksTable::available(const std::string& title) {
    std::shared_lock<RWLock> guard(lock_);
    auto it = books_.find(title); return it != books_.end() && it->second.available;
}
std::string execute(const Request& r, UsersTable& users, BooksTable& books) {
    if (!r.valid) return "failure";
    if (r.operation == "register_user") return users.register_user(r.user);
    if (r.operation == "register_book") return books.register_book(r.title);
    // Users are never deleted: validity persists after the read lock is released.
    // No operation ever holds both table locks, eliminating cross-table circular wait.
    if (!users.authenticate(r.user)) return "failure";
    if (r.operation == "lend_book") return books.lend(r.user, r.title);
    return books.give_back(r.user, r.title);
}
}
