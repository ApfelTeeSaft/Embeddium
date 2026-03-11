#pragma once
#include <string>
#include <string_view>
#include <atomic>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Config
//   Holds all configuration values parsed from the embedded config.ini.
//   Parsed once at startup; read-only after that.
//   The user can override the persisted display name at runtime via
//   AccountState — Config only holds the static startup values.
// ─────────────────────────────────────────────────────────────────────────────
struct Config {
    // [Config]
    bool        bUseConfigDisplayName = false;
    std::string displayName           = "Embeddium";

    // [Profile]
    bool bCompletedSeasonalQuests = false;
    bool bGrantFoundersPacks      = false;
    bool bAllSTWEventsActivated   = false;

    // [GameServer]
    std::string gameServerIp   = "127.0.0.1";
    int         gameServerPort = 7777;

    // [Events]
    bool        bEnableGeodeEvent       = false;
    std::string geodeEventStartDate     = "2020-01-01T00:00:00.000Z";
    bool        bEnableCrackInTheSky    = false;

    bool        bEnableS4OddityPrecursor  = false;
    bool        bEnableS4OddityExecution  = false;
    std::string s4OddityEventStartDate   = "2020-01-01T00:00:00.000Z";
    int         s4OddityEventsInterval   = 0;

    bool        bEnableS5OddityPrecursor = false;
    std::string s5OddityPrecursorDate    = "2020-01-01T00:00:00.000Z";
    bool        bEnableS5OddityExecution = false;
    std::string s5OddityExecutionDate    = "2020-01-01T00:00:00.000Z";

    bool        bEnableCubeLightning        = false;
    std::string cubeSpawnDate               = "2020-01-01T00:00:00.000Z";
    bool        bEnableBlockbusterRiskyEvent = false;
    bool        bEnableCubeLake             = false;
    std::string cubeLakeDate                = "2020-01-01T00:00:00.000Z";

    // HTTP server port (always 3551, not configurable but kept here for clarity)
    static constexpr int kHttpPort = 3551;
    // XMPP/Matchmaker WS port
    static constexpr int kWsPort   = 80;

    // Redirect target for curl hook
    static constexpr const char* kRedirectProtocol = "http";
    static constexpr const char* kRedirectHost     = "127.0.0.1";
    static constexpr const char* kRedirectPort     = "3551";
};

// ─────────────────────────────────────────────────────────────────────────────
// ConfigLoader
//   Parses an INI-format string into a Config struct.
// ─────────────────────────────────────────────────────────────────────────────
namespace ConfigLoader {

// Parse the given INI text (e.g. from embedded asset) into a Config.
Config Parse(std::string_view iniText);

// Load config from embedded asset "config.ini"
Config LoadEmbedded();

} // namespace ConfigLoader
} // namespace Embeddium
