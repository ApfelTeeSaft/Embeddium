#pragma once
#include "../Utilities/JsonUtils.h"
#include "VersionService.h"
#include "../Core/Config.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// TimelineService
//   Builds /fortnite/api/calendar/v1/timeline responses.
//   Season-specific event flags, optional Geode/CrackInTheSky/Oddity/Cube events from config.
// ─────────────────────────────────────────────────────────────────────────────
class TimelineService {
public:
    static Json BuildTimeline(const VersionInfo& ver, const Config& cfg);

private:
    static void AddSeasonEvents(Json& events, const VersionInfo& ver,
                                const Config& cfg);
    static Json MakeEvent(const char* eventType);
};

} // namespace Embeddium
