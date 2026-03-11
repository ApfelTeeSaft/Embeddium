#include "ItemShopService.h"
#include "../Assets/AssetManager.h"

namespace Embeddium {

Json ItemShopService::sCatalog_;

void ItemShopService::Init() {
    sCatalog_ = JsonUtils::ParseSafe(AssetManager::GetJSON("catalog.json"));
    Json config = JsonUtils::ParseSafe(AssetManager::GetJSON("catalog_config.json"));

    if (!sCatalog_.is_object() || !config.is_object()) return;

    auto makeCatalogEntry = []() -> Json {
        return {
            {"devName", ""},
            {"offerId", ""},
            {"fulfillmentIds", Json::array()},
            {"dailyLimit", -1},
            {"weeklyLimit", -1},
            {"monthlyLimit", -1},
            {"categories", Json::array()},
            {"prices", Json::array({
                {
                    {"currencyType", "MtxCurrency"},
                    {"currencySubType", ""},
                    {"regularPrice", 0},
                    {"finalPrice", 0},
                    {"saleExpiration", "9999-12-02T01:12:00Z"},
                    {"basePrice", 0}
                }
            })},
            {"meta", {
                {"SectionId", "Featured"},
                {"LayoutId", "Embeddium.99"},
                {"TileSize", "Small"},
                {"AnalyticOfferGroupId", "Embeddium/Attitude8"},
                {"FirstSeen", "2/2/2020"},
                {"inDate", "2018-04-30T00:00:00.000Z"},
                {"outDate", "9999-12-31T23:59:59.999Z"},
                {"color1", "#50C878"},
                {"color2", "#1B5E20"},
                {"textBackgroundColor", "#0D3D0D"}
            }},
            {"matchFilter", ""},
            {"filterWeight", 0},
            {"appStoreId", Json::array()},
            {"requirements", Json::array()},
            {"offerType", "StaticPrice"},
            {"giftInfo", {
                {"bIsEnabled", false},
                {"forcedGiftBoxTemplateId", ""},
                {"purchaseRequirements", Json::array()},
                {"giftRecordIds", Json::array()}
            }},
            {"refundable", true},
            {"metaInfo", Json::array({
                {{"key","SectionId"},{"value","Featured"}},
                {{"key","LayoutId"},{"value","Embeddium.99"}},
                {{"key","TileSize"},{"value","Small"}},
                {{"key","AnalyticOfferGroupId"},{"value","Embeddium/Attitude8"}},
                {{"key","FirstSeen"},{"value","2/2/2020"}},
                {{"key","inDate"},{"value","2018-04-30T00:00:00.000Z"}},
                {{"key","outDate"},{"value","9999-12-31T23:59:59.999Z"}},
                {{"key","color1"},{"value","#50C878"}},
                {{"key","color2"},{"value","#1B5E20"}},
                {{"key","textBackgroundColor"},{"value","#0D3D0D"}}
            })},
            {"displayAssetPath", ""},
            {"itemGrants", Json::array()},
            {"sortPriority", 0},
            {"catalogGroupPriority", 0}
        };
    };

    // Find storefront indices once
    int dailyIdx    = -1;
    int featuredIdx = -1;
    if (sCatalog_.contains("storefronts") && sCatalog_["storefronts"].is_array()) {
        for (int i = 0; i < (int)sCatalog_["storefronts"].size(); ++i) {
            const auto& sf = sCatalog_["storefronts"][i];
            std::string name = sf.value("name", "");
            if (name == "BRDailyStorefront")   dailyIdx    = i;
            if (name == "BRWeeklyStorefront")  featuredIdx = i;
        }
    }

    try {
        for (auto& [key, val] : config.items()) {
            if (!val.is_object()) continue;
            auto itemGrants = val.value("itemGrants", Json::array());
            if (!itemGrants.is_array() || itemGrants.empty()) continue;

            bool isDaily    = key.size() >= 5 &&
                              (key[0]=='d'||key[0]=='D') &&
                              (key.substr(0,5) == "daily" || key.substr(0,5) == "Daily");
            bool isFeatured = key.size() >= 8 &&
                              (key[0]=='f'||key[0]=='F') &&
                              (key.substr(0,8) == "featured" || key.substr(0,8) == "Featured");

            int targetIdx = isDaily ? dailyIdx : (isFeatured ? featuredIdx : -1);
            if (targetIdx < 0) continue;

            Json entry = makeCatalogEntry();
            entry["requirements"] = Json::array();
            entry["itemGrants"]   = Json::array();

            for (const auto& grant : itemGrants) {
                if (!grant.is_string()) continue;
                std::string tpl = grant.get<std::string>();
                if (tpl.empty()) continue;

                if (entry["devName"].get<std::string>().empty()) {
                    entry["devName"] = tpl;
                    entry["offerId"] = tpl;
                }

                entry["requirements"].push_back({
                    {"requirementType", "DenyOnItemOwnership"},
                    {"requiredId",      tpl},
                    {"minQuantity",     1}
                });
                entry["itemGrants"].push_back({
                    {"templateId", tpl},
                    {"quantity",   1}
                });
                entry["meta"]["templateId"] = tpl;
                entry["metaInfo"].push_back({{"key","templateId"},{"value",tpl}});
            }

            int price = val.value("price", 0);
            entry["prices"][0]["basePrice"]    = price;
            entry["prices"][0]["regularPrice"] = price;
            entry["prices"][0]["finalPrice"]   = price;

            if (isFeatured) {
                entry["meta"]["TileSize"]       = "Normal";
                entry["metaInfo"][2]["value"]   = "Normal";
            } else {
                entry["sortPriority"] = -1;
            }

            // Optional display assets
            std::string dap = val.value("displayAssetPath", "");
            if (!dap.empty()) {
                entry["meta"]["displayAssetPath"] = dap;
                entry["metaInfo"].push_back({{"key","displayAssetPath"},{"value",dap}});
            }
            std::string ndap = val.value("NewDisplayAssetPath", "");
            if (!ndap.empty()) {
                entry["meta"]["NewDisplayAssetPath"] = ndap;
                entry["metaInfo"].push_back({{"key","NewDisplayAssetPath"},{"value",ndap}});
            }

            if (!entry["itemGrants"].empty()) {
                sCatalog_["storefronts"][targetIdx]["catalogEntries"].push_back(entry);
            }
        }
    } catch (...) {}
}

const Json& ItemShopService::GetCatalog() {
    return sCatalog_;
}

} // namespace Embeddium
