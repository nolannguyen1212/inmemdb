#pragma once

#include <charconv>
#include <string>
#include <vector>

namespace inmemdb::protocol {

enum class ParseStatus {
    kOk,
    kNeedMore,
    kError
};

struct ParseResult {
    ParseStatus status = ParseStatus::kNeedMore;
    size_t consumed = 0;
    std::vector<std::string> args;
    std::string error;
};

const std::string kCrlf = "\r\n";

ParseResult Stop(ParseStatus status) {
    ParseResult result;
    result.status = status;
    if (status == ParseStatus::kError) {
        result.error = "invalid request";
    }
    return result;
}

ParseStatus ReadNumber(const std::string& buffer, size_t& position,
                       char mark, long long& number) {
    size_t line_end = buffer.find(kCrlf, position);
    if (line_end == std::string::npos) {
        return ParseStatus::kNeedMore;
    }
    if (buffer[position] != mark) {
        return ParseStatus::kError;
    }

    const char* first = buffer.data() + position + 1;
    const char* last = buffer.data() + line_end;
    auto [stop, error_code] = std::from_chars(first, last, number);
    if (error_code != std::errc() || stop != last) {
        return ParseStatus::kError;
    }

    position = line_end + kCrlf.size();
    return ParseStatus::kOk;
}

ParseResult ParseCommand(const std::string& buffer) {
    size_t position = 0;
    long long count = 0;
    ParseStatus status = ReadNumber(buffer, position, '*', count);
    if (status != ParseStatus::kOk) {
        return Stop(status);
    }

    std::vector<std::string> args;
    for (long long i = 0; i < count; ++i) {
        long long length = 0;
        status = ReadNumber(buffer, position, '$', length);
        if (status != ParseStatus::kOk) {
            return Stop(status);
        }
        if (length < 0) {
            return Stop(ParseStatus::kError);
        }

        size_t bulk_end = position + length;
        if (buffer.size() < bulk_end + kCrlf.size()) {
            return Stop(ParseStatus::kNeedMore);
        }
        if (buffer.compare(bulk_end, kCrlf.size(), kCrlf) != 0) {
            return Stop(ParseStatus::kError);
        }

        args.push_back(buffer.substr(position, length));
        position = bulk_end + kCrlf.size();
    }

    ParseResult result;
    result.status = ParseStatus::kOk;
    result.consumed = position;
    result.args = args;
    return result;
}

}  // namespace inmemdb::protocol
