#pragma once
#include "../Utilities/JsonUtils.h"
#include "VersionService.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// ContentService
//   Builds the /content/api/pages/fortnite-game response.
//   Patches dynamic backgrounds, lobby stages, and translations based on
//   the requesting game version.
// ─────────────────────────────────────────────────────────────────────────────
class ContentService {
public:
    static Json Build(const VersionInfo& ver,
                      std::string_view acceptLanguage);

private:
    static void ChooseTranslations(Json& obj, std::string_view lang);
    static void PatchBackgrounds(Json& contentPages, const VersionInfo& ver);
};

} // namespace Embeddium
