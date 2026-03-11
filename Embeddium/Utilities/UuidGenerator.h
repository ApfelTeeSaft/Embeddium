#pragma once
#include <string>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// UuidGenerator
//   Generates UUID v4 strings using Windows CryptGenRandom.
//   Format: xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx
// ─────────────────────────────────────────────────────────────────────────────
namespace UuidGenerator {

// Returns a random UUID v4 string (lowercase hex with dashes)
// e.g. "550e8400-e29b-41d4-a716-446655440000"
std::string MakeID();

// Returns a UUID v4 with dashes removed (32 hex chars, uppercase)
// e.g. "550E8400E29B41D4A716446655440000"
std::string MakeIDNoDashes();

} // namespace UuidGenerator
} // namespace Embeddium
