#include "Base64.h"

namespace Embeddium::Base64 {

namespace {

constexpr char kTable[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

constexpr int kDecodeTable[256] = {
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
    52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
    -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
    15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
    -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
    41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
};

}

std::string Encode(std::string_view input) {
    std::string result;
    result.reserve(((input.size() + 2) / 3) * 4);

    size_t i = 0;
    while (i + 3 <= input.size()) {
        uint32_t val = (static_cast<uint8_t>(input[i]) << 16) |
                       (static_cast<uint8_t>(input[i+1]) << 8) |
                        static_cast<uint8_t>(input[i+2]);
        result += kTable[(val >> 18) & 0x3F];
        result += kTable[(val >> 12) & 0x3F];
        result += kTable[(val >>  6) & 0x3F];
        result += kTable[(val      ) & 0x3F];
        i += 3;
    }
    if (i + 1 == input.size()) {
        uint32_t val = static_cast<uint8_t>(input[i]) << 16;
        result += kTable[(val >> 18) & 0x3F];
        result += kTable[(val >> 12) & 0x3F];
        result += '=';
        result += '=';
    } else if (i + 2 == input.size()) {
        uint32_t val = (static_cast<uint8_t>(input[i]) << 16) |
                       (static_cast<uint8_t>(input[i+1]) << 8);
        result += kTable[(val >> 18) & 0x3F];
        result += kTable[(val >> 12) & 0x3F];
        result += kTable[(val >>  6) & 0x3F];
        result += '=';
    }
    return result;
}

std::vector<uint8_t> DecodeBytes(std::string_view input) {
    std::vector<uint8_t> result;
    result.reserve((input.size() / 4) * 3);

    uint32_t val = 0;
    int bits = 0;

    for (char c : input) {
        if (c == '=') break;
        int d = kDecodeTable[static_cast<uint8_t>(c)];
        if (d < 0) continue; // skip whitespace / invalid
        val = (val << 6) | static_cast<uint32_t>(d);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            result.push_back(static_cast<uint8_t>((val >> bits) & 0xFF));
        }
    }
    return result;
}

std::string Decode(std::string_view input) {
    auto bytes = DecodeBytes(input);
    return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

} // namespace Embeddium::Base64
