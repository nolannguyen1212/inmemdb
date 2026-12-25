#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace inmemdb::protocol {

std::string SimpleString(std::string_view s) {
    return "+" + std::string(s) + "\r\n";
}

std::string Error(std::string_view s) {
    return "-" + std::string(s) + "\r\n";
}

std::string Integer(long long n) {
    return ":" + std::to_string(n) + "\r\n";
}

std::string BulkString(std::string_view s) {
    return "$" + std::to_string(s.size()) + "\r\n" + std::string(s) +
           "\r\n";
}

std::string NullBulk() {
    return "$-1\r\n";
}

std::string Array(const std::vector<std::string>& encoded) {
    std::string out = "*" + std::to_string(encoded.size()) + "\r\n";
    for (const auto& e : encoded) {
        out += e;
    }
    return out;
}

}  // namespace inmemdb::protocol
