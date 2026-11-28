#pragma once
#include <string>
namespace library {
void configure_log(std::string path, int phase, bool verbose);
void log_event(const std::string& component, const std::string& event, const std::string& details = "");
}
