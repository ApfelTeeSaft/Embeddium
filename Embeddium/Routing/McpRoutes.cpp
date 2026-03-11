#include "McpRoutes.h"
#include "../HTTP/HttpRequest.h"
#include "../HTTP/HttpResponse.h"
#include "../Backend/AccountState.h"
#include "../Backend/ProfileStore.h"
#include "../Backend/VersionService.h"
#include "../Utilities/JsonUtils.h"
#include "../Utilities/UuidGenerator.h"

#include "../Core/Log.h"

#include <chrono>
#include <sstream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <unordered_set>

namespace Embeddium::McpRoutes {

// ─────────────────────────────────────────────────────────────────────────────
// Internal helpers
// ─────────────────────────────────────────────────────────────────────────────

static std::string NowIso() {
    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    gmtime_s(&tm, &t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S.000Z");
    return ss.str();
}

// Build the outer MCP response envelope around an inner profileChanges array.
static Json MakeEnvelope(const std::string& profileId,
                          int queryRevision,
                          Json profileChanges) {
    Json* prof = ProfileStore::GetProfile(profileId);
    int   rvn  = prof ? prof->value("rvn", 0) : 0;
    int   crvn = prof ? prof->value("commandRevision", 0) : 0;

    return {
        {"profileRevision",         rvn},
        {"profileId",               profileId},
        {"profileChangesBaseRevision", queryRevision >= 0 ? queryRevision : rvn},
        {"profileChanges",          std::move(profileChanges)},
        {"profileCommandRevision",  crvn},
        {"serverTime",              NowIso()},
        {"responseVersion",         1}
    };
}

// Return a fullProfileUpdate change array for the given profileId.
static Json FullUpdate(const std::string& profileId) {
    Json* prof = ProfileStore::GetProfile(profileId);
    if (!prof) return Json::array();
    return Json::array({{{"changeType","fullProfileUpdate"},{"profile",*prof}}});
}

// Find the first item key in a profile whose templateId starts with a prefix (case-insensitive).
static std::string FindItemByPrefix(const Json& profile, std::string_view prefix) {
    if (!profile.contains("items") || !profile["items"].is_object()) return {};
    std::string pfx(prefix);
    std::transform(pfx.begin(), pfx.end(), pfx.begin(), ::tolower);
    for (const auto& [key, item] : profile["items"].items()) {
        std::string tid = item.value("templateId", "");
        std::transform(tid.begin(), tid.end(), tid.begin(), ::tolower);
        if (tid.rfind(pfx, 0) == 0) return key;
    }
    return {};
}

// Map Fortnite slot names → locker slot key used in the profile JSON
static std::string SlotKey(const std::string& slotName) {
    // The game uses these exact strings; the profile JSON uses the same.
    return slotName;
}

// ─────────────────────────────────────────────────────────────────────────────
// Core command dispatcher
// ─────────────────────────────────────────────────────────────────────────────

static HttpResponse HandleMcp(HttpRequest& req) {
    std::string accountId = req.Param("accountId");
    std::string command   = req.Param("command");
    std::string profileId = req.Query("profileId");
    if (profileId.empty()) profileId = "athena";

    Log::Debug("MCP: " + command + " [" + profileId + "] account=" + accountId);

    int rvn = -1;
    try { rvn = std::stoi(req.Query("rvn")); } catch (...) {}

    auto body = req.BodyJson();
    auto ver  = VersionService::Parse(req.UserAgent());

    // Re-init ProfileStore if the season in the User-Agent differs from what
    // was loaded at startup (season is embedded in the UA build number).
    ProfileStore::Init(ver.season, ver.build);

    // Update accountId in profile items if the profile references a placeholder.
    {
        Json* prof = ProfileStore::GetProfile(profileId);
        if (prof && prof->contains("accountId")) {
            (*prof)["accountId"] = accountId;
        }
    }

    // ── No-op commands — return fullProfileUpdate with no changes ─────────────
    static const std::unordered_set<std::string> kNoOp = {
        "QueryProfile",
        "ClientQuestLogin",
        "RecordUserEvent",
        "RemoveGiftBox",
        "MarkNewQuestNotificationSent",
        "ClaimLoginReward",
        "SetBattlePassPurchased",
        "FortRerollDailyQuests",
        "IncrementNamedCounterStat",
        "SetMtxPlatform",
        "UnlockRewardNode",
        "GetDailyMissionRewards",
        "VerifyRealMoneyPurchase",
        "PurchaseCatalogEntry",
        "GiftCatalogEntry",
        "CopySkin",
        "RefundMtxPurchase",
        "SetPinnedQuests",
        "DestroyWorldItem",
        "SetActiveBannerData",
        "SelectRandomViewedCollection",
    };

    if (kNoOp.count(command)) {
        // Just make sure the revision is current; no attribute mutation.
        return HttpResponse().Json(MakeEnvelope(profileId, rvn, FullUpdate(profileId)));
    }

    // ── SetCosmeticLockerSlot / EquipBattleRoyaleCustomization ───────────────
    if (command == "SetCosmeticLockerSlot" || command == "EquipBattleRoyaleCustomization") {
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        std::string slotName       = body.value("slotName", body.value("category", ""));
        std::string itemToSlot     = body.value("itemToSlot", body.value("itemVariant", ""));
        int         indexWithinSlot= body.value("indexWithinSlot", body.value("variantChannelTag", 0));
        std::string lockerItemKey  = body.value("lockerItem", "");

        // Resolve lockerItem key if not provided
        if (lockerItemKey.empty())
            lockerItemKey = FindItemByPrefix(*prof, "CosmeticLocker:");
        // If still not found by prefix, accept the key as-is from the body
        if (lockerItemKey.empty() || !(*prof)["items"].contains(lockerItemKey)) {
            // Fallback: first key that contains "CosmeticLocker" case-insensitively
            for (const auto& [key, item] : (*prof)["items"].items()) {
                std::string tid = item.value("templateId","");
                std::transform(tid.begin(), tid.end(), tid.begin(), ::tolower);
                if (tid.find("cosmeticlocker") != std::string::npos) {
                    lockerItemKey = key;
                    break;
                }
            }
        }

        if (!lockerItemKey.empty() && (*prof)["items"].contains(lockerItemKey)) {
            auto& locker  = (*prof)["items"][lockerItemKey];
            auto& attrs   = locker["attributes"];
            auto& slots   = attrs["locker_slots_data"]["slots"];
            auto& slotObj = slots[SlotKey(slotName)];

            if (!slotObj.contains("items") || !slotObj["items"].is_array())
                slotObj["items"] = Json::array({""});

            // Expand the items array if needed
            while ((int)slotObj["items"].size() <= indexWithinSlot)
                slotObj["items"].push_back("");

            slotObj["items"][indexWithinSlot] = itemToSlot;

            // Handle activeVariants if provided
            if (body.contains("variantUpdates") && body["variantUpdates"].is_array()) {
                if (!slotObj.contains("activeVariants") || !slotObj["activeVariants"].is_array())
                    slotObj["activeVariants"] = Json::array();
                while ((int)slotObj["activeVariants"].size() <= indexWithinSlot)
                    slotObj["activeVariants"].push_back(nullptr);
                slotObj["activeVariants"][indexWithinSlot] = body["variantUpdates"];
            }

            ProfileStore::BumpRevision("athena");

            Json changes = Json::array({{
                {"changeType",    "itemAttrChanged"},
                {"itemId",        lockerItemKey},
                {"attributeName", "locker_slots_data"},
                {"attributeValue",attrs["locker_slots_data"]}
            }});
            return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
        }

        // Fallback: fullProfileUpdate
        ProfileStore::BumpRevision("athena");
        return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));
    }

    // ── SetItemFavoriteStatusBatch / SetItemFavoriteStatus ───────────────────
    if (command == "SetItemFavoriteStatusBatch" || command == "SetItemFavoriteStatus") {
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        Json changes = Json::array();

        if (command == "SetItemFavoriteStatusBatch") {
            // itemIds: array, itemFavStatus: array of bool
            auto& itemIds    = body["itemIds"];
            auto& itemStatus = body["itemFavStatus"];
            if (itemIds.is_array()) {
                for (size_t i = 0; i < itemIds.size(); ++i) {
                    std::string itemId = itemIds[i].get<std::string>();
                    bool favored = itemStatus.is_array() && i < itemStatus.size()
                                   ? itemStatus[i].get<bool>() : false;
                    if ((*prof)["items"].contains(itemId)) {
                        (*prof)["items"][itemId]["attributes"]["favorite"] = favored;
                        changes.push_back({
                            {"changeType",    "itemAttrChanged"},
                            {"itemId",        itemId},
                            {"attributeName", "favorite"},
                            {"attributeValue",favored}
                        });
                    }
                }
            }
        } else {
            // SetItemFavoriteStatus: single itemId + itemFavStatus
            std::string itemId = body.value("itemId", "");
            bool favored = body.value("itemFavStatus", false);
            if (!itemId.empty() && (*prof)["items"].contains(itemId)) {
                (*prof)["items"][itemId]["attributes"]["favorite"] = favored;
                changes.push_back({
                    {"changeType",    "itemAttrChanged"},
                    {"itemId",        itemId},
                    {"attributeName", "favorite"},
                    {"attributeValue",favored}
                });
            }
        }

        if (!changes.empty()) {
            ProfileStore::BumpRevision("athena");
        }
        return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
    }

    // ── SetBattleRoyaleBanner ─────────────────────────────────────────────────
    if (command == "SetBattleRoyaleBanner") {
        // Updates common_core banner, but game sends to athena profile.
        // Game sends banner updates to athena profile; update stats there.
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        std::string icon  = body.value("homebaseBannerIconId", "");
        std::string color = body.value("homebaseBannerColorId", "");

        if (!icon.empty())  (*prof)["stats"]["attributes"]["banner_icon"]  = icon;
        if (!color.empty()) (*prof)["stats"]["attributes"]["banner_color"] = color;

        // Also update common_core if it exists
        Json* cc = ProfileStore::GetProfile("common_core");
        if (cc) {
            if (!icon.empty())  (*cc)["stats"]["attributes"]["banner_icon"]  = icon;
            if (!color.empty()) (*cc)["stats"]["attributes"]["banner_color"] = color;
        }

        ProfileStore::BumpRevision("athena");

        Json changes = Json::array({{
            {"changeType","statModified"},
            {"name","banner_icon"},{"value",icon}
        },{
            {"changeType","statModified"},
            {"name","banner_color"},{"value",color}
        }});
        return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
    }

    // ── SetPartyAssistQuest ───────────────────────────────────────────────────
    if (command == "SetPartyAssistQuest") {
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        std::string quest = body.value("questToPinPath", "");
        (*prof)["stats"]["attributes"]["party_assist_quest"] = quest;
        ProfileStore::BumpRevision("athena");

        Json changes = Json::array({{
            {"changeType","statModified"},
            {"name","party_assist_quest"},
            {"value",quest}
        }});
        return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
    }

    // ── SetAffiliate (SAC code) ───────────────────────────────────────────────
    if (command == "SetAffiliate") {
        Json* prof = ProfileStore::GetProfile("common_core");
        if (!prof) return HttpResponse().Json(MakeEnvelope("common_core", rvn, FullUpdate("common_core")));

        std::string affiliate = body.value("affiliateId", "");
        (*prof)["stats"]["attributes"]["mtx_affiliate"]               = affiliate;
        (*prof)["stats"]["attributes"]["mtx_affiliate_set_time"]      = NowIso();
        (*prof)["stats"]["attributes"]["mtx_affiliate_id"]            = "";

        ProfileStore::BumpRevision("common_core");

        Json changes = Json::array({{
            {"changeType","statModified"},
            {"name","mtx_affiliate"},
            {"value",affiliate}
        }});
        return HttpResponse().Json(MakeEnvelope("common_core", rvn, std::move(changes)));
    }

    // ── SetReceiveGiftsEnabled ────────────────────────────────────────────────
    if (command == "SetReceiveGiftsEnabled") {
        Json* prof = ProfileStore::GetProfile("common_core");
        if (!prof) return HttpResponse().Json(MakeEnvelope("common_core", rvn, FullUpdate("common_core")));

        bool enabled = body.value("bReceiveGifts", true);
        (*prof)["stats"]["attributes"]["receive_gifts_enabled"] = enabled;
        ProfileStore::BumpRevision("common_core");

        Json changes = Json::array({{
            {"changeType","statModified"},
            {"name","receive_gifts_enabled"},
            {"value",enabled}
        }});
        return HttpResponse().Json(MakeEnvelope("common_core", rvn, std::move(changes)));
    }

    // ── SetItemArchivedStatusBatch ────────────────────────────────────────────
    if (command == "SetItemArchivedStatusBatch") {
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        Json changes = Json::array();
        auto& itemIds    = body["itemIds"];
        auto& archivedStatus = body["itemArchivedStatus"];
        if (itemIds.is_array()) {
            for (size_t i = 0; i < itemIds.size(); ++i) {
                std::string itemId = itemIds[i].get<std::string>();
                bool archived = archivedStatus.is_array() && i < archivedStatus.size()
                               ? archivedStatus[i].get<bool>() : false;
                if ((*prof)["items"].contains(itemId)) {
                    (*prof)["items"][itemId]["attributes"]["archived"] = archived;
                    changes.push_back({
                        {"changeType",    "itemAttrChanged"},
                        {"itemId",        itemId},
                        {"attributeName", "archived"},
                        {"attributeValue",archived}
                    });
                }
            }
        }
        if (!changes.empty()) ProfileStore::BumpRevision("athena");
        return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
    }

    // ── SetCosmeticLockerName ─────────────────────────────────────────────────
    if (command == "SetCosmeticLockerName") {
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        std::string lockerItemKey = body.value("lockerItem", "");
        std::string lockerName    = body.value("name", "");

        if (!lockerItemKey.empty() && (*prof)["items"].contains(lockerItemKey)) {
            (*prof)["items"][lockerItemKey]["attributes"]["locker_name"] = lockerName;
            ProfileStore::BumpRevision("athena");
            Json changes = Json::array({{
                {"changeType",    "itemAttrChanged"},
                {"itemId",        lockerItemKey},
                {"attributeName", "locker_name"},
                {"attributeValue",lockerName}
            }});
            return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
        }
        return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));
    }

    // ── SetVariantMarkedSeen ──────────────────────────────────────────────────
    if (command == "SetVariantMarkedSeen") {
        Json* prof = ProfileStore::GetProfile("athena");
        if (!prof) return HttpResponse().Json(MakeEnvelope("athena", rvn, FullUpdate("athena")));

        Json changes = Json::array();
        if (body.contains("request") && body["request"].is_object()) {
            for (const auto& [itemId, seenVariants] : body["request"].items()) {
                if ((*prof)["items"].contains(itemId)) {
                    auto& attrs = (*prof)["items"][itemId]["attributes"];
                    if (!attrs.contains("variants") || !attrs["variants"].is_array()) continue;
                    for (auto& variant : attrs["variants"]) {
                        std::string ch = variant.value("channel","");
                        if (seenVariants.contains(ch) && seenVariants[ch].is_array()) {
                            for (const auto& seen : seenVariants[ch]) {
                                std::string tag = seen.get<std::string>();
                                bool found = false;
                                if (variant.contains("owned") && variant["owned"].is_array()) {
                                    for (const auto& o : variant["owned"])
                                        if (o.get<std::string>() == tag) { found = true; break; }
                                }
                                if (!found) {
                                    if (!variant.contains("owned")) variant["owned"] = Json::array();
                                    variant["owned"].push_back(tag);
                                }
                            }
                        }
                    }
                    changes.push_back({
                        {"changeType",    "itemAttrChanged"},
                        {"itemId",        itemId},
                        {"attributeName", "variants"},
                        {"attributeValue",attrs["variants"]}
                    });
                }
            }
        }
        if (!changes.empty()) ProfileStore::BumpRevision("athena");
        return HttpResponse().Json(MakeEnvelope("athena", rvn, std::move(changes)));
    }

    // ── SetActiveHeroLoadout (STW campaign) ───────────────────────────────────
    if (command == "SetActiveHeroLoadout") {
        // No-op for BR; campaign profile update
        return HttpResponse().Json(MakeEnvelope(profileId, rvn, FullUpdate(profileId)));
    }

    // ── Unknown / catch-all ───────────────────────────────────────────────────
    return HttpResponse().Json(MakeEnvelope(profileId, rvn, FullUpdate(profileId)));
}

// ─────────────────────────────────────────────────────────────────────────────
// RegisterAll
// ─────────────────────────────────────────────────────────────────────────────

void RegisterAll(Router& router) {
    // All three MCP endpoint prefixes map to the same dispatcher
    router.Post("/fortnite/api/game/v2/profile/:accountId/client/:command",
                HandleMcp);
    router.Post("/fortnite/api/game/v2/profile/:accountId/dedicated_server/:command",
                HandleMcp);
    router.Post("/fortnite/api/game/v2/profile/:accountId/public/:command",
                HandleMcp);

    // Season/build init ping — game sends this before first MCP call
    router.Post("/fortnite/api/game/v2/profile/:accountId/client/QueryProfile",
                HandleMcp);
}

} // namespace Embeddium::McpRoutes
