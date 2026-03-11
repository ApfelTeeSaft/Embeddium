#include <string>
#include "Config.h"
#include "../Assets/AssetManager.h"
#include "../Utilities/StringUtils.h"
#include <unordered_map>

namespace Embeddium::ConfigLoader {

namespace {

// Very simple INI parser: supports [Section] and key=value pairs.
// Comments with # or ; are stripped. Section and key names are case-insensitive.
struct IniData {
    // section -> (key -> value)
    std::unordered_map<std::string,
        std::unordered_map<std::string, std::string>> sections;

    std::string Get(std::string_view section, std::string_view key,
                    std::string_view def = "") const {
        std::string s = StringUtils::ToLower(section);
        std::string k = StringUtils::ToLower(key);
        auto sit = sections.find(s);
        if (sit == sections.end()) return std::string(def);
        auto kit = sit->second.find(k);
        if (kit == sit->second.end()) return std::string(def);
        return kit->second;
    }

    bool GetBool(std::string_view section, std::string_view key, bool def = false) const {
        std::string v = StringUtils::ToLower(Get(section, key));
        if (v == "true" || v == "1" || v == "yes") return true;
        if (v == "false" || v == "0" || v == "no") return false;
        return def;
    }

    int GetInt(std::string_view section, std::string_view key, int def = 0) const {
        std::string v = Get(section, key);
        if (v.empty()) return def;
        try { return std::stoi(v); } catch (...) { return def; }
    }
};

IniData ParseIni(std::string_view text) {
    IniData data;
    std::string currentSection;

    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) nl = text.size();

        std::string line(text.substr(pos, nl - pos));
        pos = nl + 1;

        // Strip \r from Windows line endings
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // Strip comments
        auto commentPos = line.find('#');
        if (commentPos != std::string::npos) line.resize(commentPos);
        commentPos = line.find(';');
        if (commentPos != std::string::npos) line.resize(commentPos);

        line = StringUtils::Trim(line);
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = StringUtils::ToLower(line.substr(1, line.size() - 2));
            continue;
        }

        auto eq = line.find('=');
        if (eq != std::string::npos) {
            std::string key   = StringUtils::ToLower(StringUtils::Trim(line.substr(0, eq)));
            std::string value = StringUtils::Trim(line.substr(eq + 1));
            data.sections[currentSection][key] = value;
        }
    }
    return data;
}

}

Config Parse(std::string_view iniText) {
    IniData ini = ParseIni(iniText);
    Config cfg;

    // [Config]
    cfg.bUseConfigDisplayName = ini.GetBool("config", "bUseConfigDisplayName", false);
    cfg.displayName           = ini.Get("config", "displayName", "Embeddium");

    // [Profile]
    cfg.bCompletedSeasonalQuests = ini.GetBool("profile", "bCompletedSeasonalQuests", false);
    cfg.bGrantFoundersPacks      = ini.GetBool("profile", "bGrantFoundersPacks", false);
    cfg.bAllSTWEventsActivated   = ini.GetBool("profile", "bAllSTWEventsActivated", false);

    // [GameServer]
    cfg.gameServerIp   = ini.Get("gameserver", "ip", "127.0.0.1");
    cfg.gameServerPort = ini.GetInt("gameserver", "port", 7777);

    // [Events]
    cfg.bEnableGeodeEvent       = ini.GetBool("events", "bEnableGeodeEvent", false);
    cfg.geodeEventStartDate     = ini.Get("events", "geodeEventStartDate", "2020-01-01T00:00:00.000Z");
    cfg.bEnableCrackInTheSky    = ini.GetBool("events", "bEnableCrackInTheSky", false);

    cfg.bEnableS4OddityPrecursor = ini.GetBool("events", "bEnableS4OddityPrecursor", false);
    cfg.bEnableS4OddityExecution = ini.GetBool("events", "bEnableS4OddityExecution", false);
    cfg.s4OddityEventStartDate   = ini.Get("events", "S4OddityEventStartDate", "2020-01-01T00:00:00.000Z");
    cfg.s4OddityEventsInterval   = ini.GetInt("events", "S4OddityEventsInterval", 0);

    cfg.bEnableS5OddityPrecursor = ini.GetBool("events", "bEnableS5OddityPrecursor", false);
    cfg.s5OddityPrecursorDate    = ini.Get("events", "S5OddityPrecursorDate", "2020-01-01T00:00:00.000Z");
    cfg.bEnableS5OddityExecution = ini.GetBool("events", "bEnableS5OddityExecution", false);
    cfg.s5OddityExecutionDate    = ini.Get("events", "S5OddityExecutionDate", "2020-01-01T00:00:00.000Z");

    cfg.bEnableCubeLightning         = ini.GetBool("events", "bEnableCubeLightning", false);
    cfg.cubeSpawnDate                = ini.Get("events", "cubeSpawnDate", "2020-01-01T00:00:00.000Z");
    cfg.bEnableBlockbusterRiskyEvent = ini.GetBool("events", "bEnableBlockbusterRiskyEvent", false);
    cfg.bEnableCubeLake              = ini.GetBool("events", "bEnableCubeLake", false);
    cfg.cubeLakeDate                 = ini.Get("events", "cubeLakeDate", "2020-01-01T00:00:00.000Z");

    return cfg;
}

Config LoadEmbedded() {
    auto text = AssetManager::GetText("config.ini");
    return Parse(text);
}

} // namespace Embeddium::ConfigLoader
