#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <algorithm>
#include <sstream>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// StringUtils
//   Collection of stateless string helpers used throughout the codebase.
// ─────────────────────────────────────────────────────────────────────────────
namespace StringUtils {

// Case-insensitive comparison
bool IEquals(std::string_view a, std::string_view b);

// Checks whether 'str' starts with 'prefix' (case-sensitive)
bool StartsWith(std::string_view str, std::string_view prefix);

// Checks whether 'str' ends with 'suffix' (case-sensitive)
bool EndsWith(std::string_view str, std::string_view suffix);

// Checks whether 'str' contains 'needle' (case-sensitive)
bool Contains(std::string_view str, std::string_view needle);

// Case-insensitive Contains
bool ContainsI(std::string_view str, std::string_view needle);

// Returns a lowercased copy of str
std::string ToLower(std::string_view str);

// Returns an uppercased copy of str
std::string ToUpper(std::string_view str);

// Replace all occurrences of 'from' with 'to' in subject (returns new string)
std::string ReplaceAll(std::string subject, std::string_view from, std::string_view to);

// Case-insensitive ReplaceAll
std::string ReplaceAllI(std::string subject, std::string_view from, std::string_view to);

// Split string by delimiter
std::vector<std::string> Split(std::string_view str, char delimiter);

// Trim leading and trailing whitespace
std::string Trim(std::string_view str);

// Join a vector of strings with a separator
std::string Join(const std::vector<std::string>& parts, std::string_view separator);

// Decode a URL-encoded query string parameter
std::string UrlDecode(std::string_view encoded);

} // namespace StringUtils
} // namespace Embeddium
