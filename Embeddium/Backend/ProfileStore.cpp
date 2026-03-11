#include "ProfileStore.h"
#include "../Assets/AssetManager.h"
#include "../Utilities/JsonUtils.h"

#include <chrono>
#include <sstream>
#include <iomanip>

namespace Embeddium {

std::unordered_map<std::string, Json> ProfileStore::sProfiles_;

static std::string NowIso() {
    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S.000Z");
    return ss.str();
}

void ProfileStore::LoadProfile(std::string_view profileId) {
    std::string assetKey = "profiles/" + std::string(profileId) + ".json";
    auto text = AssetManager::GetJSON(assetKey);
    Json j    = JsonUtils::ParseSafe(text);

    if (!j.is_object()) j = Json::object();

    // Ensure mandatory fields exist
    if (!j.contains("rvn"))             j["rvn"]             = 0;
    if (!j.contains("commandRevision")) j["commandRevision"] = 0;
    if (!j.contains("items"))           j["items"]           = Json::object();
    if (!j.contains("stats"))           j["stats"]           = Json::object();
    if (!j["stats"].contains("attributes"))
        j["stats"]["attributes"] = Json::object();

    sProfiles_[std::string(profileId)] = std::move(j);
}

void ProfileStore::ApplyAthenaSeason(Json& athena, int season, float build) {
    // Mirror mcp.js middleware: patch athena stats with season-specific data
    auto seasonDataText = AssetManager::GetJSON("Athena/SeasonData.json");
    Json seasonData     = JsonUtils::ParseSafe(seasonDataText);

    athena["stats"]["attributes"]["season_num"] = season;

    std::string key = "Season" + std::to_string(season);
    if (seasonData.contains(key)) {
        const auto& sd = seasonData[key];
        athena["stats"]["attributes"]["book_purchased"] =
            JsonUtils::GetBool(sd, "battlePassPurchased", false);
        athena["stats"]["attributes"]["book_level"] =
            JsonUtils::GetInt(sd, "battlePassTier", 1);
        athena["stats"]["attributes"]["season_match_boost"] =
            JsonUtils::GetInt(sd, "battlePassXPBoost", 0);
        athena["stats"]["attributes"]["season_friend_match_boost"] =
            JsonUtils::GetInt(sd, "battlePassXPFriendBoost", 0);
    }

    (void)build; // reserved for future build-specific patches
}

void ProfileStore::Init(int season, float build) {
    for (const auto* name : kProfileNames) {
        LoadProfile(name);
    }

    // Apply season-specific stat defaults to athena profile
    auto it = sProfiles_.find("athena");
    if (it != sProfiles_.end()) {
        ApplyAthenaSeason(it->second, season, build);
    }
}

Json* ProfileStore::GetProfile(std::string_view profileId) {
    auto it = sProfiles_.find(std::string(profileId));
    return it != sProfiles_.end() ? &it->second : nullptr;
}

int ProfileStore::BumpRevision(std::string_view profileId) {
    Json* p = GetProfile(profileId);
    if (!p) return -1;
    int newRvn = (*p)["rvn"].get<int>() + 1;
    (*p)["rvn"]             = newRvn;
    (*p)["commandRevision"] = (*p)["commandRevision"].get<int>() + 1;
    return newRvn;
}

Json ProfileStore::BuildResponse(std::string_view profileId,
                                  int queryRevision,
                                  Json applyChanges) {
    Json* p = GetProfile(profileId);
    if (!p) {
        return {{"error", "Profile not found"}};
    }

    int currentRvn     = (*p)["rvn"].get<int>();
    int commandRev     = (*p)["commandRevision"].get<int>();
    int baseRevision   = currentRvn; // before any bump that just happened

    // If client is out of sync, send a full profile update
    if (queryRevision != -1 && queryRevision != currentRvn - 1
        && !applyChanges.empty()) {
        applyChanges = Json::array();
        applyChanges.push_back({
            {"changeType", "fullProfileUpdate"},
            {"profile",    *p}
        });
    }

    return {
        {"profileRevision",          currentRvn},
        {"profileId",                std::string(profileId)},
        {"profileChangesBaseRevision", baseRevision},
        {"profileChanges",           applyChanges},
        {"profileCommandRevision",   commandRev},
        {"serverTime",               NowIso()},
        {"responseVersion",          1}
    };
}

} // namespace Embeddium
