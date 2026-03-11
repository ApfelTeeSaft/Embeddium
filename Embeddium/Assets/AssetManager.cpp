#include "AssetManager.h"
#include "EmbeddedAssets.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Static storage
// ─────────────────────────────────────────────────────────────────────────────
std::unordered_map<std::string, std::string_view>      AssetManager::sTextAssets;
std::unordered_map<std::string, std::span<const uint8_t>> AssetManager::sBinaryAssets;

void AssetManager::RegisterText(std::string name, const char* data, size_t size) {
    sTextAssets.emplace(std::move(name), std::string_view(data, size));
}

void AssetManager::RegisterBinary(std::string name, const uint8_t* data, size_t size) {
    sBinaryAssets.emplace(std::move(name), std::span<const uint8_t>(data, size));
}

// ─────────────────────────────────────────────────────────────────────────────
// Init — registers all embedded assets from EmbeddedAssets.cpp.
// Must be called exactly once before any Get* call.
// ─────────────────────────────────────────────────────────────────────────────
void AssetManager::Init() {
    using namespace EmbeddedAssets;

    // ── Config ──────────────────────────────────────────────────────────────
    RegisterText("config.ini",             kConfigIni,           kConfigIniSize);
    RegisterText("catalog_config.json",    kCatalogConfigJson,   kCatalogConfigJsonSize);

    // ── Responses: top-level ────────────────────────────────────────────────
    RegisterText("catalog.json",           kCatalogJson,         kCatalogJsonSize);
    RegisterText("keychain.json",          kKeychainJson,        kKeychainJsonSize);
    RegisterText("SAC.json",               kSACJson,             kSACJsonSize);
    RegisterText("privacy.json",           kPrivacyJson,         kPrivacyJsonSize);
    RegisterText("friendslist.json",       kFriendslistJson,     kFriendslistJsonSize);
    RegisterText("friendslist2.json",      kFriendslist2Json,    kFriendslist2JsonSize);
    RegisterText("epic-settings.json",     kEpicSettingsJson,    kEpicSettingsJsonSize);
    RegisterText("contentpages.json",      kContentPagesJson,    kContentPagesJsonSize);
    RegisterText("sdkv1.json",             kSdkV1Json,           kSdkV1JsonSize);

    // ── Responses: Athena ───────────────────────────────────────────────────
    RegisterText("Athena/motd.json",             kAthenaMOTDJson,           kAthenaMOTDJsonSize);
    RegisterText("Athena/quests.json",           kAthenaQuestsJson,         kAthenaQuestsJsonSize);
    RegisterText("Athena/SeasonData.json",       kAthenaSeasonDataJson,     kAthenaSeasonDataJsonSize);
    RegisterText("Athena/seasonPasses.json",     kAthenaSeasonPassesJson,   kAthenaSeasonPassesJsonSize);
    RegisterText("Athena/sparkTracks.json",      kAthenaSparkTracksJson,    kAthenaSparkTracksJsonSize);
    RegisterText("Athena/winterfestRewards.json",kAthenaWinterfestJson,     kAthenaWinterfestJsonSize);

    RegisterText("Athena/BattlePass/Season2.json",  kBPSeason2Json,  kBPSeason2JsonSize);
    RegisterText("Athena/BattlePass/Season3.json",  kBPSeason3Json,  kBPSeason3JsonSize);
    RegisterText("Athena/BattlePass/Season4.json",  kBPSeason4Json,  kBPSeason4JsonSize);
    RegisterText("Athena/BattlePass/Season5.json",  kBPSeason5Json,  kBPSeason5JsonSize);
    RegisterText("Athena/BattlePass/Season6.json",  kBPSeason6Json,  kBPSeason6JsonSize);
    RegisterText("Athena/BattlePass/Season7.json",  kBPSeason7Json,  kBPSeason7JsonSize);
    RegisterText("Athena/BattlePass/Season8.json",  kBPSeason8Json,  kBPSeason8JsonSize);
    RegisterText("Athena/BattlePass/Season9.json",  kBPSeason9Json,  kBPSeason9JsonSize);
    RegisterText("Athena/BattlePass/Season10.json", kBPSeason10Json, kBPSeason10JsonSize);

    RegisterText("Athena/Discovery/discovery_api_assets.json",
                 kDiscoveryApiAssetsJson,  kDiscoveryApiAssetsJsonSize);
    RegisterText("Athena/Discovery/discovery_frontend.json",
                 kDiscoveryFrontendJson,   kDiscoveryFrontendJsonSize);

    RegisterText("Athena/Tournament/history.json",
                 kTournamentHistoryJson,   kTournamentHistoryJsonSize);
    RegisterText("Athena/Tournament/tournament.json",
                 kTournamentJson,          kTournamentJsonSize);
    RegisterText("Athena/Tournament/leaderboard.json",
                 kTournamentLeaderboardJson, kTournamentLeaderboardJsonSize);
    RegisterText("Athena/Tournament/tournamentandhistory.json",
                 kTournamentAndHistoryJson, kTournamentAndHistoryJsonSize);

    // ── Responses: Campaign ─────────────────────────────────────────────────
    RegisterText("Campaign/cardPackData.json",   kCampaignCardPackDataJson,  kCampaignCardPackDataJsonSize);
    RegisterText("Campaign/heroNames.json",      kCampaignHeroNamesJson,     kCampaignHeroNamesJsonSize);
    RegisterText("Campaign/quests.json",         kCampaignQuestsJson,        kCampaignQuestsJsonSize);
    RegisterText("Campaign/expeditionData.json", kCampaignExpeditionDataJson,kCampaignExpeditionDataJsonSize);
    RegisterText("Campaign/rewards.json",        kCampaignRewardsJson,       kCampaignRewardsJsonSize);
    RegisterText("Campaign/transformItemIDS.json",kCampaignTransformItemJson, kCampaignTransformItemJsonSize);
    RegisterText("Campaign/survivorData.json",   kCampaignSurvivorDataJson,  kCampaignSurvivorDataJsonSize);
    RegisterText("Campaign/dailyRewards.json",   kCampaignDailyRewardsJson,  kCampaignDailyRewardsJsonSize);
    RegisterText("Campaign/worldstw.json",       kCampaignWorldSTWJson,      kCampaignWorldSTWJsonSize);

    // ── Profiles (default state) ─────────────────────────────────────────────
    RegisterText("profiles/athena.json",
                 kProfileAthenaJson,                kProfileAthenaJsonSize);
    RegisterText("profiles/common_core.json",
                 kProfileCommonCoreJson,             kProfileCommonCoreJsonSize);
    RegisterText("profiles/common_public.json",
                 kProfileCommonPublicJson,           kProfileCommonPublicJsonSize);
    RegisterText("profiles/campaign.json",
                 kProfileCampaignJson,               kProfileCampaignJsonSize);
    RegisterText("profiles/profile0.json",
                 kProfileProfile0Json,               kProfileProfile0JsonSize);
    RegisterText("profiles/collection_book_people0.json",
                 kProfileCollectionBookPeople0Json,  kProfileCollectionBookPeople0JsonSize);
    RegisterText("profiles/collection_book_schematics0.json",
                 kProfileCollectionBookSchematics0Json, kProfileCollectionBookSchematics0JsonSize);
    RegisterText("profiles/collections.json",
                 kProfileCollectionsJson,            kProfileCollectionsJsonSize);
    RegisterText("profiles/creative.json",
                 kProfileCreativeJson,               kProfileCreativeJsonSize);
    RegisterText("profiles/metadata.json",
                 kProfileMetadataJson,               kProfileMetadataJsonSize);
    RegisterText("profiles/outpost0.json",
                 kProfileOutpost0Json,               kProfileOutpost0JsonSize);
    RegisterText("profiles/theater0.json",
                 kProfileTheater0Json,               kProfileTheater0JsonSize);

    // ── CloudStorage INI files ───────────────────────────────────────────────
    RegisterText("CloudStorage/DefaultEngine.ini",
                 kCloudStorageDefaultEngineIni,      kCloudStorageDefaultEngineIniSize);
    RegisterText("CloudStorage/DefaultGame.ini",
                 kCloudStorageDefaultGameIni,        kCloudStorageDefaultGameIniSize);
    RegisterText("CloudStorage/DefaultInput.ini",
                 kCloudStorageDefaultInputIni,       kCloudStorageDefaultInputIniSize);
    RegisterText("CloudStorage/DefaultRuntimeOptions.ini",
                 kCloudStorageDefaultRuntimeOptionsIni,
                 kCloudStorageDefaultRuntimeOptionsIniSize);

    // ── CloudDir binary / text assets ───────────────────────────────────────
    RegisterBinary("CloudDir/embeddiumServer.manifest",
                   kCloudDirManifest,  kCloudDirManifestSize);
    RegisterBinary("CloudDir/embeddiumServer.chunk",
                   kCloudDirChunk,     kCloudDirChunkSize);
    RegisterText("CloudDir/Full.ini",
                 kCloudDirFullIni,     kCloudDirFullIniSize);
}

// ─────────────────────────────────────────────────────────────────────────────
// Accessors
// ─────────────────────────────────────────────────────────────────────────────
std::string_view AssetManager::GetJSON(std::string_view name) {
    auto it = sTextAssets.find(std::string(name));
    if (it == sTextAssets.end()) return {};
    return it->second;
}

std::string_view AssetManager::GetText(std::string_view name) {
    auto it = sTextAssets.find(std::string(name));
    if (it == sTextAssets.end()) return {};
    return it->second;
}

std::span<const uint8_t> AssetManager::GetBinary(std::string_view name) {
    auto it = sBinaryAssets.find(std::string(name));
    if (it == sBinaryAssets.end()) return {};
    return it->second;
}

bool AssetManager::Has(std::string_view name) {
    std::string key(name);
    return sTextAssets.count(key) || sBinaryAssets.count(key);
}

} // namespace Embeddium
