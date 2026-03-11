#pragma once
#include <string>
#include <string_view>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// VersionInfo
//   Parsed from the game's User-Agent header.
// ─────────────────────────────────────────────────────────────────────────────
struct VersionInfo {
    int         season = 2;
    float       build  = 2.0f;
    std::string CL;
    std::string lobby  = "LobbyWinterDecor";
};

// ─────────────────────────────────────────────────────────────────────────────
// VersionService
//   Parses User-Agent → VersionInfo.
// ─────────────────────────────────────────────────────────────────────────────
class VersionService {
public:
    // Parse "Fortnite/++Fortnite+Release-5.41-CL-4166579 ..." user-agent
    static VersionInfo Parse(std::string_view userAgent);
};

} // namespace Embeddium
