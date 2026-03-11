#include "VersionService.h"
#include "../Utilities/StringUtils.h"

#include <cstdlib>
#include <cmath>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Parses Fortnite User-Agent strings into VersionInfo.
//
//   User-Agent examples:
//     Fortnite/++Fortnite+Release-5.41-CL-4166579-Windows
//     Fortnite/++Fortnite+Release-12.41-CL-12905909,netCL-12905909
//
//   Parsing rules (from functions.js):
//     CL:     split on '-', take [3], strip trailing comma-anything
//             fallback: split on '-', take [1], strip +anything
//     Build:  strip up to "Release-", take [0] after another '-',
//             if has 3 dot-parts: compress to A.BC
//     season: Build.split('.')[0]
//     lobby:  "LobbySeason{season}", fallback "LobbyWinterDecor"
// ─────────────────────────────────────────────────────────────────────────────
VersionInfo VersionService::Parse(std::string_view ua) {
    VersionInfo out;
    if (ua.empty()) return out;

    std::string s(ua);

    // ── CL extraction ────────────────────────────────────────────────────────
    {
        auto parts = StringUtils::Split(s, '-');
        if (parts.size() >= 4) {
            // Primary: parts[3] before comma
            std::string cl = parts[3];
            auto comma = cl.find(',');
            if (comma != std::string::npos) cl = cl.substr(0, comma);
            // Check if numeric
            bool isNum = !cl.empty();
            for (char c : cl) if (c < '0' || c > '9') { isNum = false; break; }
            if (isNum) out.CL = cl;
        }
        if (out.CL.empty() && parts.size() >= 2) {
            // Fallback: parts[1] before '+'
            std::string cl = parts[1];
            auto plus = cl.find('+');
            if (plus != std::string::npos) cl = cl.substr(0, plus);
            bool isNum = !cl.empty();
            for (char c : cl) if (c < '0' || c > '9') { isNum = false; break; }
            if (isNum) out.CL = cl;
        }
    }

    // ── Build extraction ─────────────────────────────────────────────────────
    {
        auto relPos = s.find("Release-");
        if (relPos != std::string::npos) {
            std::string_view after = std::string_view(s).substr(relPos + 8);
            // Take everything up to the next '-'
            auto dash = after.find('-');
            std::string buildStr = std::string(
                dash != std::string_view::npos ? after.substr(0, dash) : after);

            // If 3 parts (e.g. "5.41.0"), compress to "5.410"
            auto dotParts = StringUtils::Split(buildStr, '.');
            if (dotParts.size() == 3) {
                buildStr = dotParts[0] + "." + dotParts[1] + dotParts[2];
            }

            try {
                float build = std::stof(buildStr);
                if (!std::isnan(build) && !std::isinf(build)) {
                    out.build  = build;
                    out.season = static_cast<int>(build);
                }
            } catch (...) {}
        }
    }

    // ── Lobby ────────────────────────────────────────────────────────────────
    if (out.season > 0) {
        out.lobby = "LobbySeason" + std::to_string(out.season);
    } else {
        out.lobby  = "LobbyWinterDecor";
        out.season = 2;
        out.build  = 2.0f;
    }

    return out;
}

} // namespace Embeddium
