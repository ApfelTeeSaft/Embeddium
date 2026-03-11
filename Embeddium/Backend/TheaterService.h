#pragma once
#include "../Utilities/JsonUtils.h"
#include "VersionService.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// TheaterService
//   Builds the StW theater response from the embedded worldstw.json asset.
//   Applies per-version path patches and merges seasonal theater/mission data.
// ─────────────────────────────────────────────────────────────────────────────
class TheaterService {
public:
    static Json Build(const VersionInfo& ver);
};

} // namespace Embeddium
