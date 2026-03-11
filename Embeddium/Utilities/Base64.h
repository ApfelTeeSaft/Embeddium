#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Base64
//   Standard RFC 4648 base64 encode/decode.
//   Used for XMPP SASL PLAIN authentication.
// ─────────────────────────────────────────────────────────────────────────────
namespace Base64 {

std::string Encode(std::string_view input);
std::string Decode(std::string_view input);

// Decode to raw bytes
std::vector<uint8_t> DecodeBytes(std::string_view input);

} // namespace Base64
} // namespace Embeddium
