#include "TimelineService.h"
#include <chrono>
#include <sstream>
#include <iomanip>

namespace Embeddium {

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

Json TimelineService::MakeEvent(const char* eventType) {
    return {
        {"eventType",   eventType},
        {"activeUntil", "9999-01-01T00:00:00.000Z"},
        {"activeSince", "2020-01-01T00:00:00.000Z"}
    };
}

void TimelineService::AddSeasonEvents(Json& events, const VersionInfo& ver,
                                       const Config& cfg) {
    float b  = ver.build;
    int   s  = ver.season;

    switch (s) {
    case 3:
        events.push_back(MakeEvent("EventFlag.Spring2018Phase1"));
        if (b >= 3.1f) events.push_back(MakeEvent("EventFlag.Spring2018Phase2"));
        if (b >= 3.3f) events.push_back(MakeEvent("EventFlag.Spring2018Phase3"));
        if (b >= 3.4f) events.push_back(MakeEvent("EventFlag.Spring2018Phase4"));
        break;

    case 4:
        events.push_back(MakeEvent("EventFlag.Blockbuster2018"));
        events.push_back(MakeEvent("EventFlag.Blockbuster2018Phase1"));
        if (b >= 4.3f) events.push_back(MakeEvent("EventFlag.Blockbuster2018Phase2"));
        if (b >= 4.4f) events.push_back(MakeEvent("EventFlag.Blockbuster2018Phase3"));
        if (b >= 4.5f) events.push_back(MakeEvent("EventFlag.Blockbuster2018Phase4"));
        if (cfg.bEnableBlockbusterRiskyEvent)
            events.push_back(MakeEvent("EventFlag.Blockbuster2018Phase5"));
        break;

    case 5:
        events.push_back(MakeEvent("EventFlag.RoadTrip2018"));
        events.push_back(MakeEvent("EventFlag.Horde"));
        events.push_back(MakeEvent("EventFlag.Anniversary2018_BR"));
        events.push_back(MakeEvent("EventFlag.LTM_Heist"));
        if (b == 5.10f) events.push_back(MakeEvent("EventFlag.BirthdayBattleBus"));
        break;

    case 6:
        events.push_back(MakeEvent("EventFlag.LTM_Fortnitemares"));
        events.push_back(MakeEvent("EventFlag.LTM_LilKevin"));
        if (b >= 6.20f) {
            events.push_back(MakeEvent("EventFlag.Fortnitemares"));
            events.push_back(MakeEvent("EventFlag.FortnitemaresPhase1"));
            events.push_back(MakeEvent("POI0"));
        }
        if (b >= 6.22f) events.push_back(MakeEvent("EventFlag.FortnitemaresPhase2"));
        if (b == 6.20f || b == 6.21f) {
            events.push_back(MakeEvent("EventFlag.LobbySeason6Halloween"));
            events.push_back(MakeEvent("EventFlag.HalloweenBattleBus"));
        }
        break;

    case 7:
        events.push_back(MakeEvent("EventFlag.Frostnite"));
        events.push_back(MakeEvent("EventFlag.LTM_14DaysOfFortnite"));
        events.push_back(MakeEvent("EventFlag.LTE_Festivus"));
        events.push_back(MakeEvent("EventFlag.LTM_WinterDeimos"));
        events.push_back(MakeEvent("EventFlag.LTE_S7_OverTime"));
        break;

    case 8:
        events.push_back(MakeEvent("EventFlag.Spring2019"));
        events.push_back(MakeEvent("EventFlag.Spring2019.Phase1"));
        events.push_back(MakeEvent("EventFlag.LTM_Ashton"));
        events.push_back(MakeEvent("EventFlag.LTM_Goose"));
        events.push_back(MakeEvent("EventFlag.LTM_HighStakes"));
        events.push_back(MakeEvent("EventFlag.LTE_BootyBay"));
        if (b >= 8.2f) events.push_back(MakeEvent("EventFlag.Spring2019.Phase2"));
        break;

    case 9:
        events.push_back(MakeEvent("EventFlag.Season9.Phase1"));
        events.push_back(MakeEvent("EventFlag.Anniversary2019_BR"));
        events.push_back(MakeEvent("EventFlag.LTM_14DaysOfSummer"));
        events.push_back(MakeEvent("EventFlag.LTM_Mash"));
        events.push_back(MakeEvent("EventFlag.LTM_Wax"));
        if (b >= 9.2f) events.push_back(MakeEvent("EventFlag.Season9.Phase2"));
        break;

    case 10:
        events.push_back(MakeEvent("EventFlag.Mayday"));
        events.push_back(MakeEvent("EventFlag.Season10.Phase2"));
        events.push_back(MakeEvent("EventFlag.Season10.Phase3"));
        events.push_back(MakeEvent("EventFlag.LTE_BlackMonday"));
        events.push_back(MakeEvent("EventFlag.S10_Oak"));
        events.push_back(MakeEvent("EventFlag.S10_Mystery"));
        for (int i = 1; i <= 10; ++i) {
            std::string ef = "EventFlag.Season10_UrgentMission_" + std::to_string(i);
            events.push_back(MakeEvent(ef.c_str()));
        }
        break;

    case 11:
        events.push_back(MakeEvent("EventFlag.LTE_CoinCollectXP"));
        events.push_back(MakeEvent("EventFlag.LTE_Fortnitemares2019"));
        events.push_back(MakeEvent("EventFlag.LTE_Galileo_Feats"));
        events.push_back(MakeEvent("EventFlag.LTE_Galileo"));
        events.push_back(MakeEvent("EventFlag.LTE_WinterFest2019"));
        if (b >= 11.2f) events.push_back(MakeEvent("EventFlag.Starlight"));
        if (b < 11.3f) {
            if (b >= 11.01f) events.push_back(MakeEvent("EventFlag.Season11.Fortnitemares.Quests.Phase1"));
            if (b >= 11.10f) {
                events.push_back(MakeEvent("EventFlag.Season11.Fortnitemares.Quests.Phase2"));
                events.push_back(MakeEvent("EventFlag.Season11.Fortnitemares.Quests.Phase3"));
                events.push_back(MakeEvent("EventFlag.Season11.Fortnitemares.Quests.Phase4"));
                events.push_back(MakeEvent("EventFlag.StormKing.Landmark"));
            }
        } else {
            events.push_back(MakeEvent("EventFlag.HolidayDeco"));
            events.push_back(MakeEvent("EventFlag.Season11.WinterFest.Quests.Phase1"));
            events.push_back(MakeEvent("EventFlag.Season11.WinterFest.Quests.Phase2"));
            events.push_back(MakeEvent("EventFlag.Season11.WinterFest.Quests.Phase3"));
            events.push_back(MakeEvent("EventFlag.Season11.Frostnite"));
        }
        if (b == 11.31f || b == 11.40f) {
            events.push_back(MakeEvent("EventFlag.Winterfest.Tree"));
            events.push_back(MakeEvent("EventFlag.LTE_WinterFest"));
            events.push_back(MakeEvent("EventFlag.LTE_WinterFest2019"));
        }
        break;

    case 12:
        events.push_back(MakeEvent("EventFlag.LTE_SpyGames"));
        events.push_back(MakeEvent("EventFlag.LTE_JerkyChallenges"));
        events.push_back(MakeEvent("EventFlag.LTE_Oro"));
        events.push_back(MakeEvent("EventFlag.LTE_StormTheAgency"));
        break;

    case 14:
        events.push_back(MakeEvent("EventFlag.LTE_Fortnitemares_2020"));
        break;

    case 15:
        for (int i = 1; i <= 15; ++i) {
            char buf[64];
            snprintf(buf, sizeof(buf), "EventFlag.LTQ_S15_Legendary_Week_%02d", i);
            events.push_back(MakeEvent(buf));
        }
        events.push_back(MakeEvent("EventFlag.Event_HiddenRole"));
        events.push_back(MakeEvent("EventFlag.Event_OperationSnowdown"));
        events.push_back(MakeEvent("EventFlag.Event_PlumRetro"));
        break;

    case 16:
        for (int i = 1; i <= 12; ++i) {
            char buf[64];
            snprintf(buf, sizeof(buf), "EventFlag.LTQ_S16_Legendary_Week_%02d", i);
            events.push_back(MakeEvent(buf));
        }
        events.push_back(MakeEvent("EventFlag.Event_NBA_Challenges"));
        events.push_back(MakeEvent("EventFlag.Event_Spire_Challenges"));
        break;

    case 17:
        events.push_back(MakeEvent("EventFlag.Event_TheMarch"));
        events.push_back(MakeEvent("EventFlag.Event_FnCS_S17"));
        for (int i = 1; i <= 16; ++i) {
            char buf[64];
            snprintf(buf, sizeof(buf), "EventFlag.LTQ_S17_Legendary_Week_%02d", i);
            events.push_back(MakeEvent(buf));
        }
        break;

    case 18:
        events.push_back(MakeEvent("EventFlag.Event_Fortnitemares2021"));
        events.push_back(MakeEvent("EventFlag.Event_Fortnitemares2021_Quests"));
        events.push_back(MakeEvent("EventFlag.Event_Winterfest2021"));
        events.push_back(MakeEvent("EventFlag.Event_Winterfest2021_Quests"));
        events.push_back(MakeEvent("EventFlag.Event_Winterfest2021_FnCS"));
        break;

    case 19:
        events.push_back(MakeEvent("EventFlag.Event_Winterfest2021"));
        events.push_back(MakeEvent("EventFlag.Event_Winterfest2021_Quests"));
        break;

    default:
        break;
    }

    // ── Config-driven optional events ────────────────────────────────────────

    if (cfg.bEnableGeodeEvent) {
        events.push_back({
            {"eventType",   "EventFlag.LTE_Geode"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.geodeEventStartDate}
        });
    }

    if (cfg.bEnableCrackInTheSky) {
        events.push_back(MakeEvent("EventFlag.LTE_WatchTheSky"));
    }

    // Season 4 Oddity
    if (cfg.bEnableS4OddityPrecursor) {
        events.push_back({
            {"eventType",   "EventFlag.S4OddityPrecursor"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.s4OddityEventStartDate}
        });
    }
    if (cfg.bEnableS4OddityExecution) {
        events.push_back({
            {"eventType",   "EventFlag.S4OddityExecution"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.s4OddityEventStartDate}
        });
    }

    // Season 5 Oddity
    if (cfg.bEnableS5OddityPrecursor) {
        events.push_back({
            {"eventType",   "EventFlag.S5OddityPrecursor"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.s5OddityPrecursorDate}
        });
    }
    if (cfg.bEnableS5OddityExecution) {
        events.push_back({
            {"eventType",   "EventFlag.S5OddityExecution"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.s5OddityExecutionDate}
        });
    }

    // Cube events
    if (cfg.bEnableCubeLightning) {
        events.push_back({
            {"eventType",   "EventFlag.CubeLightning"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.cubeSpawnDate}
        });
    }
    if (cfg.bEnableCubeLake) {
        events.push_back({
            {"eventType",   "EventFlag.CubeLake"},
            {"activeUntil", "9999-01-01T00:00:00.000Z"},
            {"activeSince", cfg.cubeLakeDate}
        });
    }
}

Json TimelineService::BuildTimeline(const VersionInfo& ver, const Config& cfg) {
    std::string now = NowIso();

    Json activeEvents = Json::array();
    activeEvents.push_back({
        {"eventType",   "EventFlag.Season" + std::to_string(ver.season)},
        {"activeUntil", "9999-01-01T00:00:00.000Z"},
        {"activeSince", "2020-01-01T00:00:00.000Z"}
    });
    activeEvents.push_back({
        {"eventType",   "EventFlag." + ver.lobby},
        {"activeUntil", "9999-01-01T00:00:00.000Z"},
        {"activeSince", "2020-01-01T00:00:00.000Z"}
    });

    AddSeasonEvents(activeEvents, ver, cfg);

    return {
        {"channels", {
            {"client-matchmaking", {
                {"states",          Json::array()},
                {"cacheExpire",     "9999-01-01T00:00:00.000Z"}
            }},
            {"client-events", {
                {"states", Json::array({
                    {
                        {"validFrom",        "2020-01-01T00:00:00.000Z"},
                        {"activeEvents",     activeEvents},
                        {"state", {
                            {"activeStorefronts", Json::array()},
                            {"eventNamedWeights", Json::object()},
                            {"activeEvents",      activeEvents},
                            {"seasonNumber",      ver.season},
                            {"seasonTemplateId",  "AthenaSeason:athenaseason" + std::to_string(ver.season)},
                            {"matchXpBonusPoints", 0},
                            {"eventPunchCardTemplateId", ""},
                            {"seasonBegin",       "2020-01-01T00:00:00.000Z"},
                            {"seasonEnd",         "9999-01-01T00:00:00.000Z"},
                            {"seasonDisplayedEnd","9999-01-01T00:00:00.000Z"},
                            {"weeklyStoreEnd",    "9999-01-01T00:00:00.000Z"},
                            {"stwEventStoreEnd",  "9999-01-01T00:00:00.000Z"},
                            {"stwWeeklyStoreEnd", "9999-01-01T00:00:00.000Z"},
                            {"sectionStoreEnds",  Json::object()},
                            {"dailyStoreEnd",     "9999-01-01T00:00:00.000Z"}
                        }}
                    }
                })},
                {"cacheExpire",     "9999-01-01T00:00:00.000Z"}
            }}
        }},
        {"cacheIntervalMins", 30},
        {"currentTime",       now}
    };
}

} // namespace Embeddium
