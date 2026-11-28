#include "common/protocol.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>
void check(bool b) { if (!b) throw std::runtime_error("protocol assertion failed"); }
int main() {
    using namespace library;
    check(parse_command(" \r").skip); check(parse_command("#comment").skip);
    check(parse_command("Register\r").operation == "Register");
    check(parse_command("Sleep 0.125\r").seconds == .125);
    check(parse_command("Sleep 0").seconds == 0);
    for (const auto& line : {"Sleep -1", "Sleep nan", "Sleep inf", "Sleep 1x", "Sleep", "Register x", "Lend", "Foo", "Sleep 100000", "Return x y"}) {
        bool error = false; try { parse_command(line); } catch (...) { error = true; } check(error);
    }
    for (const auto& line : {"register_user alice", "register_book Book", "lend_book 1 Book", "return_book 2 Book"}) check(parse_request(line).valid);
    for (const auto& line : {"", "unknown", "register_user", "register_user x y", "lend_book 0 Book", "lend_book -1 Book", "return_book 1"}) check(!parse_request(line).valid);
    std::cout << "PASS: grammar, CRLF, empty/comment, fractional sleep, malformed/negative/nonfinite inputs\n";
}
