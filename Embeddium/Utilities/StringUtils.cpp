#include "StringUtils.h"
#include <cctype>
#include <stdexcept>

namespace Embeddium::StringUtils {

bool IEquals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower((unsigned char)a[i]) != std::tolower((unsigned char)b[i]))
            return false;
    }
    return true;
}

bool StartsWith(std::string_view str, std::string_view prefix) {
    return str.size() >= prefix.size() &&
           str.substr(0, prefix.size()) == prefix;
}

bool EndsWith(std::string_view str, std::string_view suffix) {
    return str.size() >= suffix.size() &&
           str.substr(str.size() - suffix.size()) == suffix;
}

bool Contains(std::string_view str, std::string_view needle) {
    return str.find(needle) != std::string_view::npos;
}

bool ContainsI(std::string_view str, std::string_view needle) {
    if (needle.empty()) return true;
    if (needle.size() > str.size()) return false;
    std::string haystack = ToLower(str);
    std::string n = ToLower(needle);
    return haystack.find(n) != std::string::npos;
}

std::string ToLower(std::string_view str) {
    std::string result(str);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return (char)std::tolower(c); });
    return result;
}

std::string ToUpper(std::string_view str) {
    std::string result(str);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return (char)std::toupper(c); });
    return result;
}

std::string ReplaceAll(std::string subject, std::string_view from, std::string_view to) {
    if (from.empty()) return subject;
    size_t pos = 0;
    while ((pos = subject.find(from, pos)) != std::string::npos) {
        subject.replace(pos, from.size(), to);
        pos += to.size();
    }
    return subject;
}

std::string ReplaceAllI(std::string subject, std::string_view from, std::string_view to) {
    if (from.empty()) return subject;
    std::string lower_subject = ToLower(subject);
    std::string lower_from = ToLower(from);
    std::string result;
    size_t pos = 0;
    while (true) {
        size_t found = lower_subject.find(lower_from, pos);
        if (found == std::string::npos) {
            result += subject.substr(pos);
            break;
        }
        result += subject.substr(pos, found - pos);
        result += to;
        pos = found + from.size();
    }
    return result;
}

std::vector<std::string> Split(std::string_view str, char delimiter) {
    std::vector<std::string> result;
    size_t start = 0;
    size_t pos;
    while ((pos = str.find(delimiter, start)) != std::string_view::npos) {
        result.emplace_back(str.substr(start, pos - start));
        start = pos + 1;
    }
    result.emplace_back(str.substr(start));
    return result;
}

std::string Trim(std::string_view str) {
    size_t start = 0;
    while (start < str.size() && std::isspace((unsigned char)str[start])) ++start;
    size_t end = str.size();
    while (end > start && std::isspace((unsigned char)str[end - 1])) --end;
    return std::string(str.substr(start, end - start));
}

std::string Join(const std::vector<std::string>& parts, std::string_view separator) {
    std::string result;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) result += separator;
        result += parts[i];
    }
    return result;
}

std::string UrlDecode(std::string_view encoded) {
    std::string result;
    result.reserve(encoded.size());
    for (size_t i = 0; i < encoded.size(); ++i) {
        if (encoded[i] == '%' && i + 2 < encoded.size()) {
            char hi = encoded[i + 1];
            char lo = encoded[i + 2];
            auto hexVal = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };
            int h = hexVal(hi), l = hexVal(lo);
            if (h >= 0 && l >= 0) {
                result += static_cast<char>((h << 4) | l);
                i += 2;
                continue;
            }
        } else if (encoded[i] == '+') {
            result += ' ';
            continue;
        }
        result += encoded[i];
    }
    return result;
}

} // namespace Embeddium::StringUtils
