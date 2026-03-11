#pragma once
#include "../Utilities/JsonUtils.h"
#include <string>
#include <string_view>
#include <unordered_map>
#include <optional>
#include <functional>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// ProfileStore
//   Manages all 12 MCP profiles in memory.  Loaded from embedded assets at
//   startup; mutated by MCP operations.
//
//   All profile access is synchronous — safe for single-session DLL use.
//
//   Revision model:
//     profile.rvn           — incremented on each mutation
//     profile.commandRevision — incremented alongside rvn
//
//   The MCP response pattern:
//     If queryRevision == profileRevision:
//         return specific ApplyProfileChanges entries
//     Else:
//         return [{changeType:"fullProfileUpdate", profile: <profile>}]
// ─────────────────────────────────────────────────────────────────────────────
class ProfileStore {
public:
    static void Init(int season, float build);

    // Get a reference to a profile by name (e.g. "athena", "common_core")
    // Returns nullptr if not found
    static Json* GetProfile(std::string_view profileId);

    // Increment rvn + commandRevision on the named profile
    // Returns the new revision, or -1 if not found
    static int BumpRevision(std::string_view profileId);

    // Build an MCP response envelope
    // If queryRevision != profile.rvn, returns fullProfileUpdate
    static Json BuildResponse(std::string_view profileId,
                               int queryRevision,
                               Json applyChanges);

    // Known profile names
    static constexpr const char* kProfileNames[] = {
        "athena", "common_core", "common_public", "campaign",
        "profile0", "collection_book_people0", "collection_book_schematics0",
        "collections", "creative", "metadata", "outpost0", "theater0"
    };

private:
    static void LoadProfile(std::string_view profileId);
    static void ApplyAthenaSeason(Json& athena, int season, float build);

    static std::unordered_map<std::string, Json> sProfiles_;
};

} // namespace Embeddium
