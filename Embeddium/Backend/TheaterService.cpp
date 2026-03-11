#include "TheaterService.h"
#include "../Assets/AssetManager.h"
#include "../Utilities/StringUtils.h"

#include <chrono>
#include <sstream>
#include <iomanip>

namespace Embeddium {

Json TheaterService::Build(const VersionInfo& ver) {
    auto text = AssetManager::GetText("Campaign/worldstw.json");
    if (text.empty()) return Json::object();

    // Apply string-level patches before parsing (mirrors JS string.replace())
    std::string theater(text);

    float b = ver.build;

    // 30.20+ path migration
    if (b >= 30.20f) {
        theater = StringUtils::ReplaceAllI(theater,
            "/Game/World/ZoneThemes",
            "/STW_Zones/World/ZoneThemes");
        theater = StringUtils::ReplaceAllI(theater,
            "\"DataTable'/Game/",
            "\"/Script/Engine.DataTable'/Game/");
    }

    // 15.30+: /Game/ → /SaveTheWorld/ (but keep DataTables on /Game/)
    if (b >= 15.30f) {
        theater = StringUtils::ReplaceAllI(theater,
            "/Game/",
            "/SaveTheWorld/");
        theater = StringUtils::ReplaceAllI(theater,
            "\"DataTable'/SaveTheWorld/",
            "\"DataTable'/Game/");
    }

    // Patch mission refresh date
    {
        auto now  = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::tm tm{};
        gmtime_s(&tm, &time);

        int hour = tm.tm_hour;
        if (ver.season >= 9) {
            tm.tm_hour = 23; tm.tm_min = 59; tm.tm_sec = 59;
        } else {
            if (hour < 6)       { tm.tm_hour = 5;  tm.tm_min = 59; tm.tm_sec = 59; }
            else if (hour < 12) { tm.tm_hour = 11; tm.tm_min = 59; tm.tm_sec = 59; }
            else if (hour < 18) { tm.tm_hour = 17; tm.tm_min = 59; tm.tm_sec = 59; }
            else                { tm.tm_hour = 23; tm.tm_min = 59; tm.tm_sec = 59; }
        }
        // milliseconds
        std::ostringstream ss;
        ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S.999Z");
        theater = StringUtils::ReplaceAllI(theater,
            "2017-07-25T23:59:59.999Z", ss.str());
    }

    Json j = JsonUtils::ParseSafe(theater);
    if (!j.is_object()) return Json::object();

    // Merge seasonal sub-data into main arrays
    if (j.contains("Seasonal") && j["Seasonal"].is_object()) {
        std::string seasonKey = "Season" + std::to_string(ver.season);
        if (j["Seasonal"].contains(seasonKey)) {
            const auto& sd = j["Seasonal"][seasonKey];

            if (sd.contains("theaters") && sd["theaters"].is_array()) {
                if (!j.contains("theaters") || !j["theaters"].is_array())
                    j["theaters"] = Json::array();
                for (const auto& t : sd["theaters"])
                    j["theaters"].push_back(t);
            }
            if (sd.contains("missions") && sd["missions"].is_array()) {
                if (!j.contains("missions") || !j["missions"].is_array())
                    j["missions"] = Json::array();
                for (const auto& m : sd["missions"])
                    j["missions"].push_back(m);
            }
            if (sd.contains("missionAlerts") && sd["missionAlerts"].is_array()) {
                if (!j.contains("missionAlerts") || !j["missionAlerts"].is_array())
                    j["missionAlerts"] = Json::array();
                for (const auto& ma : sd["missionAlerts"])
                    j["missionAlerts"].push_back(ma);
            }
        }
        j.erase("Seasonal");
    }

    return j;
}

} // namespace Embeddium
