#include "common/protocol.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace library {
std::vector<std::string> tokens(const std::string& line) {
    std::istringstream in(line); std::vector<std::string> result;
    for (std::string t; in >> t;) result.push_back(t);
    return result;
}
bool valid_name(const std::string& name) {
    return !name.empty() && name.size() <= 128 && std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
    });
}
bool valid_id(const std::string& id) {
    return !id.empty() && id.size() <= 18 && id.front() != '0' && std::all_of(id.begin(), id.end(), [](char c) { return c >= '0' && c <= '9'; });
}
Request parse_request(const std::string& line) {
    auto t = tokens(line); Request r;
    if (t.empty()) return r;
    r.operation = t[0];
    if (t.size() == 2 && r.operation == "register_user" && valid_name(t[1])) { r.user = t[1]; r.valid = true; }
    if (t.size() == 2 && r.operation == "register_book" && valid_name(t[1])) { r.title = t[1]; r.valid = true; }
    if (t.size() == 3 && (r.operation == "lend_book" || r.operation == "return_book") && valid_id(t[1]) && valid_name(t[2])) {
        r.user = t[1]; r.title = t[2]; r.valid = true;
    }
    return r;
}
Command parse_command(const std::string& line) {
    auto t = tokens(line); Command c;
    if (t.empty() || t[0].front() == '#') { c.skip = true; return c; }
    c.operation = t[0];
    if (c.operation == "Register" && t.size() == 1) return c;
    if ((c.operation == "Register_book" || c.operation == "Lend" || c.operation == "Return") && t.size() == 2 && valid_name(t[1])) { c.argument = t[1]; return c; }
    if (c.operation == "Sleep" && t.size() == 2) {
        std::size_t consumed = 0;
        try { c.seconds = std::stod(t[1], &consumed); } catch (...) { throw std::runtime_error("invalid Sleep duration"); }
        if (consumed != t[1].size() || !std::isfinite(c.seconds) || c.seconds < 0 || c.seconds > 86400) throw std::runtime_error("Sleep must be finite and in [0,86400] seconds");
        return c;
    }
    throw std::runtime_error("unknown command, invalid arguments or invalid name: " + line);
}
}
