#pragma once
#include <string>
#include <vector>
namespace library {
std::vector<std::string> tokens(const std::string& line);
bool valid_name(const std::string& name);
bool valid_id(const std::string& id);
struct Request { std::string operation, user, title; bool valid = false; };
Request parse_request(const std::string& line);
struct Command { std::string operation, argument; double seconds = 0; bool skip = false; };
Command parse_command(const std::string& line);
}
