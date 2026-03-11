#include "UuidGenerator.h"
#include <Windows.h>
#include <bcrypt.h>
#include <array>
#include <cstdint>
#include <cstdio>

#pragma comment(lib, "Bcrypt.lib")

namespace Embeddium::UuidGenerator {

namespace {

// Fills buffer with cryptographically random bytes using BCrypt.
bool RandomBytes(void* buf, size_t len) {
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_RNG_ALGORITHM, nullptr, 0)))
        return false;
    bool ok = BCRYPT_SUCCESS(BCryptGenRandom(hAlg, static_cast<PUCHAR>(buf),
                                              static_cast<ULONG>(len), 0));
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return ok;
}

}

std::string MakeID() {
    std::array<uint8_t, 16> bytes{};
    if (!RandomBytes(bytes.data(), bytes.size())) {
        // Fallback: use system tick count seeded xorshift (not crypto-safe but acceptable)
        uint64_t seed = static_cast<uint64_t>(GetTickCount64());
        for (size_t i = 0; i < 16; ++i) {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            bytes[i] = static_cast<uint8_t>(seed & 0xFF);
        }
    }

    // Set UUID v4 version bits
    bytes[6] = (bytes[6] & 0x0F) | 0x40; // version 4
    bytes[8] = (bytes[8] & 0x3F) | 0x80; // variant bits

    char buf[37];
    snprintf(buf, sizeof(buf),
        "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        bytes[0],  bytes[1],  bytes[2],  bytes[3],
        bytes[4],  bytes[5],
        bytes[6],  bytes[7],
        bytes[8],  bytes[9],
        bytes[10], bytes[11], bytes[12], bytes[13], bytes[14], bytes[15]);
    return buf;
}

std::string MakeIDNoDashes() {
    std::array<uint8_t, 16> bytes{};
    if (!RandomBytes(bytes.data(), bytes.size())) {
        uint64_t seed = static_cast<uint64_t>(GetTickCount64());
        for (size_t i = 0; i < 16; ++i) {
            seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
            bytes[i] = static_cast<uint8_t>(seed & 0xFF);
        }
    }
    bytes[6] = (bytes[6] & 0x0F) | 0x40;
    bytes[8] = (bytes[8] & 0x3F) | 0x80;

    char buf[33];
    snprintf(buf, sizeof(buf),
        "%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X",
        bytes[0],  bytes[1],  bytes[2],  bytes[3],
        bytes[4],  bytes[5],  bytes[6],  bytes[7],
        bytes[8],  bytes[9],  bytes[10], bytes[11],
        bytes[12], bytes[13], bytes[14], bytes[15]);
    return buf;
}

} // namespace Embeddium::UuidGenerator
