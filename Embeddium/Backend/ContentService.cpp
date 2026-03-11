#include "ContentService.h"
#include "../Assets/AssetManager.h"
#include "../Utilities/StringUtils.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Mirrors chooseTranslationsInJSON() from functions.js
// ─────────────────────────────────────────────────────────────────────────────
void ContentService::ChooseTranslations(Json& obj, std::string_view lang) {
    if (obj.is_array()) {
        for (auto& elem : obj) ChooseTranslations(elem, lang);
    } else if (obj.is_object()) {
        for (auto& [k, v] : obj.items()) {
            if (v.is_object()) {
                if (v.contains(std::string(lang))) {
                    v = v[std::string(lang)];
                } else if (v.contains("en")) {
                    v = v["en"];
                } else {
                    ChooseTranslations(v, lang);
                }
            }
        }
    }
}

void ContentService::PatchBackgrounds(Json& cp, const VersionInfo& ver) {
    float b = ver.build;
    int   s = ver.season;

    try {
        auto& bgs = cp["dynamicbackgrounds"]["backgrounds"]["backgrounds"];
        std::string season = "season" + std::to_string(s) + (s >= 21 ? "00" : "");
        bgs[0]["stage"] = season;
        bgs[1]["stage"] = season;

        switch (s) {
        case 9:
            cp["lobby"]["backgroundimage"] = "";
            cp["lobby"]["stage"]           = "default";
            break;
        case 10:
            bgs[0]["stage"] = "seasonx";
            bgs[1]["stage"] = "seasonx";
            break;
        case 20:
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-bp20-lobby-2048x1024-d89eb522746c.png";
            break;
        case 21:
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/s21-lobby-background-2048x1024-2e7112b25dc3.jpg";
            break;
        case 22:
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-bp22-lobby-square-2048x2048-2048x2048-e4e90c6e8018.jpg";
            break;
        case 23:
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-bp23-lobby-2048x1024-2048x1024-26f2c1b27f63.png";
            break;
        case 24:
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-ch4s2-bp-lobby-4096x2048-edde08d15f7e.jpg";
            break;
        case 25:
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/s25-lobby-4k-4096x2048-4a832928e11f.jpg";
            bgs[1]["backgroundimage"] = "https://cdn2.unrealengine.com/fn-shop-ch4s3-04-1920x1080-785ce1d90213.png";
            break;
        case 27:
            bgs[0]["stage"] = "rufus";
            break;
        default:
            if (s < 9 || s > 19) {
                bgs[0]["stage"]           = "defaultnotris";
                bgs[0]["backgroundimage"] = "https://fortnite-public-service-prod11.ol.epicgames.com/images/lightlobbybg.png";
            }
            break;
        }

        // Build-specific overrides
        if (b == 9.30f) {
            cp["lobby"]["stage"] = "summer";
        } else if (b == 11.10f) {
            bgs[0]["stage"] = "fortnitemares";
            bgs[1]["stage"] = "fortnitemares";
        } else if (b == 11.31f || b == 11.40f) {
            bgs[0]["stage"] = "winter19";
            bgs[1]["stage"] = "winter19";
        } else if (b == 19.01f) {
            bgs[0]["stage"]           = "winter2021";
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-bp19-lobby-xmas-2048x1024-f85d2684b4af.png";
            cp["subgameinfo"]["battleroyale"]["image"] = "https://cdn2.unrealengine.com/19br-wf-subgame-select-512x1024-16d8bb0f218f.jpg";
            cp["specialoffervideo"]["bSpecialOfferEnabled"] = "true";
        } else if (b == 20.40f) {
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-bp20-40-armadillo-glowup-lobby-2048x2048-2048x2048-3b83b887cc7f.jpg";
        } else if (b == 21.10f) {
            bgs[0]["stage"] = "season2100";
        } else if (b == 21.30f) {
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/nss-lobbybackground-2048x1024-f74a14565061.jpg";
            bgs[0]["stage"]           = "season2130";
        } else if (b == 23.10f) {
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-bp23-winterfest-lobby-square-2048x2048-2048x2048-277a476e5ca6.png";
            cp["specialoffervideo"]["bSpecialOfferEnabled"] = "true";
        } else if (b == 25.11f) {
            bgs[0]["backgroundimage"] = "https://cdn2.unrealengine.com/t-s25-14dos-lobby-4096x2048-2be24969eee3.jpg";
        }

        // Older builds use external image for news
        if (b < 5.30f) {
            const char* im0 = "https://fortnite-public-service-prod11.ol.epicgames.com/images/discord-s.png";
            const char* im1 = "https://fortnite-public-service-prod11.ol.epicgames.com/images/embeddium-s.png";
            cp["savetheworldnews"]["news"]["messages"][0]["image"] = im0;
            cp["savetheworldnews"]["news"]["messages"][1]["image"] = im1;
            cp["battleroyalenews"]["news"]["messages"][0]["image"] = im0;
            cp["battleroyalenews"]["news"]["messages"][1]["image"] = im1;
        }
    } catch (...) {}
}

Json ContentService::Build(const VersionInfo& ver,
                            std::string_view acceptLanguage) {
    Json cp = JsonUtils::ParseSafe(AssetManager::GetJSON("contentpages.json"));
    if (!cp.is_object()) return Json::object();

    // Resolve language
    std::string lang = "en";
    if (!acceptLanguage.empty()) {
        std::string al(acceptLanguage);
        if (al != "es-419" && al != "pt-BR") {
            auto dash = al.find('-');
            lang = dash != std::string::npos ? al.substr(0, dash) : al;
        } else {
            lang = al;
        }
    }

    ChooseTranslations(cp, lang);
    PatchBackgrounds(cp, ver);
    return cp;
}

} // namespace Embeddium
