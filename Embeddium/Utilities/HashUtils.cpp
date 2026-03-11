#include "HashUtils.h"
#include <Windows.h>
#include <bcrypt.h>
#include <cstdio>
#include <stdexcept>

#pragma comment(lib, "Bcrypt.lib")

namespace Embeddium::HashUtils {

namespace {

// Generic BCrypt hash helper.
std::vector<uint8_t> BCryptHash(LPCWSTR algorithm,
                                const uint8_t* data, size_t dataLen) {
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;

    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&hAlg, algorithm, nullptr, 0)))
        return {};

    DWORD hashLen = 0, cbData = 0;
    BCryptGetProperty(hAlg, BCRYPT_HASH_LENGTH,
                      reinterpret_cast<PUCHAR>(&hashLen), sizeof(DWORD), &cbData, 0);

    std::vector<uint8_t> result(hashLen);

    if (BCRYPT_SUCCESS(BCryptCreateHash(hAlg, &hHash, nullptr, 0, nullptr, 0, 0))) {
        BCryptHashData(hHash, const_cast<PUCHAR>(data), static_cast<ULONG>(dataLen), 0);
        BCryptFinishHash(hHash, result.data(), hashLen, 0);
        BCryptDestroyHash(hHash);
    }

    BCryptCloseAlgorithmProvider(hAlg, 0);
    return result;
}

std::string ToHex(const std::vector<uint8_t>& bytes) {
    std::string result;
    result.resize(bytes.size() * 2);
    for (size_t i = 0; i < bytes.size(); ++i) {
        snprintf(&result[i * 2], 3, "%02x", bytes[i]);
    }
    return result;
}

}

std::string SHA1Hex(std::string_view data) {
    return ToHex(BCryptHash(BCRYPT_SHA1_ALGORITHM,
                             reinterpret_cast<const uint8_t*>(data.data()),
                             data.size()));
}

std::string SHA1Hex(const std::vector<uint8_t>& data) {
    return ToHex(BCryptHash(BCRYPT_SHA1_ALGORITHM, data.data(), data.size()));
}

std::string SHA256Hex(std::string_view data) {
    return ToHex(BCryptHash(BCRYPT_SHA256_ALGORITHM,
                             reinterpret_cast<const uint8_t*>(data.data()),
                             data.size()));
}

std::string SHA256Hex(const std::vector<uint8_t>& data) {
    return ToHex(BCryptHash(BCRYPT_SHA256_ALGORITHM, data.data(), data.size()));
}

} // namespace Embeddium::HashUtils
