#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// HashUtils
//   SHA1 and SHA256 via Windows BCrypt API.
//   Used by CloudStorageService to compute file integrity hashes.
// ─────────────────────────────────────────────────────────────────────────────
namespace HashUtils {

// Returns lowercase hex SHA-1 of data
std::string SHA1Hex(std::string_view data);
std::string SHA1Hex(const std::vector<uint8_t>& data);

// Returns lowercase hex SHA-256 of data
std::string SHA256Hex(std::string_view data);
std::string SHA256Hex(const std::vector<uint8_t>& data);

} // namespace HashUtils
} // namespace Embeddium
