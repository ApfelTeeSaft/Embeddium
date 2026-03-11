#pragma once
#include <cstddef>
#include <cstdint>

// ─────────────────────────────────────────────────────────────────────────────
// EmbeddedAssets
//   Declarations for all assets compiled directly into the DLL binary.
//   Definitions are in EmbeddedAssets.cpp (auto-generated from source files).
//
//   Binary assets (manifest, chunk) are uint8_t arrays.
//   All other assets (JSON, INI) are null-terminated char arrays.
// ─────────────────────────────────────────────────────────────────────────────
namespace Embeddium::EmbeddedAssets {

// ── Config ───────────────────────────────────────────────────────────────────
extern const char   kConfigIni[];
extern const size_t kConfigIniSize;

extern const char   kCatalogConfigJson[];
extern const size_t kCatalogConfigJsonSize;

// ── Responses: top-level ─────────────────────────────────────────────────────
extern const char   kCatalogJson[];
extern const size_t kCatalogJsonSize;

extern const char   kKeychainJson[];
extern const size_t kKeychainJsonSize;

extern const char   kSACJson[];
extern const size_t kSACJsonSize;

extern const char   kPrivacyJson[];
extern const size_t kPrivacyJsonSize;

extern const char   kFriendslistJson[];
extern const size_t kFriendslistJsonSize;

extern const char   kFriendslist2Json[];
extern const size_t kFriendslist2JsonSize;

extern const char   kEpicSettingsJson[];
extern const size_t kEpicSettingsJsonSize;

extern const char   kContentPagesJson[];
extern const size_t kContentPagesJsonSize;

extern const char   kSdkV1Json[];
extern const size_t kSdkV1JsonSize;

// ── Responses: Athena ─────────────────────────────────────────────────────────
extern const char   kAthenaMOTDJson[];
extern const size_t kAthenaMOTDJsonSize;

extern const char   kAthenaQuestsJson[];
extern const size_t kAthenaQuestsJsonSize;

extern const char   kAthenaSeasonDataJson[];
extern const size_t kAthenaSeasonDataJsonSize;

extern const char   kAthenaSeasonPassesJson[];
extern const size_t kAthenaSeasonPassesJsonSize;

extern const char   kAthenaSparkTracksJson[];
extern const size_t kAthenaSparkTracksJsonSize;

extern const char   kAthenaWinterfestJson[];
extern const size_t kAthenaWinterfestJsonSize;

extern const char   kBPSeason2Json[];
extern const size_t kBPSeason2JsonSize;

extern const char   kBPSeason3Json[];
extern const size_t kBPSeason3JsonSize;

extern const char   kBPSeason4Json[];
extern const size_t kBPSeason4JsonSize;

extern const char   kBPSeason5Json[];
extern const size_t kBPSeason5JsonSize;

extern const char   kBPSeason6Json[];
extern const size_t kBPSeason6JsonSize;

extern const char   kBPSeason7Json[];
extern const size_t kBPSeason7JsonSize;

extern const char   kBPSeason8Json[];
extern const size_t kBPSeason8JsonSize;

extern const char   kBPSeason9Json[];
extern const size_t kBPSeason9JsonSize;

extern const char   kBPSeason10Json[];
extern const size_t kBPSeason10JsonSize;

extern const char   kDiscoveryApiAssetsJson[];
extern const size_t kDiscoveryApiAssetsJsonSize;

extern const char   kDiscoveryFrontendJson[];
extern const size_t kDiscoveryFrontendJsonSize;

extern const char   kTournamentHistoryJson[];
extern const size_t kTournamentHistoryJsonSize;

extern const char   kTournamentJson[];
extern const size_t kTournamentJsonSize;

extern const char   kTournamentLeaderboardJson[];
extern const size_t kTournamentLeaderboardJsonSize;

extern const char   kTournamentAndHistoryJson[];
extern const size_t kTournamentAndHistoryJsonSize;

// ── Responses: Campaign ───────────────────────────────────────────────────────
extern const char   kCampaignCardPackDataJson[];
extern const size_t kCampaignCardPackDataJsonSize;

extern const char   kCampaignHeroNamesJson[];
extern const size_t kCampaignHeroNamesJsonSize;

extern const char   kCampaignQuestsJson[];
extern const size_t kCampaignQuestsJsonSize;

extern const char   kCampaignExpeditionDataJson[];
extern const size_t kCampaignExpeditionDataJsonSize;

extern const char   kCampaignRewardsJson[];
extern const size_t kCampaignRewardsJsonSize;

extern const char   kCampaignTransformItemJson[];
extern const size_t kCampaignTransformItemJsonSize;

extern const char   kCampaignSurvivorDataJson[];
extern const size_t kCampaignSurvivorDataJsonSize;

extern const char   kCampaignDailyRewardsJson[];
extern const size_t kCampaignDailyRewardsJsonSize;

extern const char   kCampaignWorldSTWJson[];
extern const size_t kCampaignWorldSTWJsonSize;

// ── Profiles (default initial state) ─────────────────────────────────────────
extern const char   kProfileAthenaJson[];
extern const size_t kProfileAthenaJsonSize;

extern const char   kProfileCommonCoreJson[];
extern const size_t kProfileCommonCoreJsonSize;

extern const char   kProfileCommonPublicJson[];
extern const size_t kProfileCommonPublicJsonSize;

extern const char   kProfileCampaignJson[];
extern const size_t kProfileCampaignJsonSize;

extern const char   kProfileProfile0Json[];
extern const size_t kProfileProfile0JsonSize;

extern const char   kProfileCollectionBookPeople0Json[];
extern const size_t kProfileCollectionBookPeople0JsonSize;

extern const char   kProfileCollectionBookSchematics0Json[];
extern const size_t kProfileCollectionBookSchematics0JsonSize;

extern const char   kProfileCollectionsJson[];
extern const size_t kProfileCollectionsJsonSize;

extern const char   kProfileCreativeJson[];
extern const size_t kProfileCreativeJsonSize;

extern const char   kProfileMetadataJson[];
extern const size_t kProfileMetadataJsonSize;

extern const char   kProfileOutpost0Json[];
extern const size_t kProfileOutpost0JsonSize;

extern const char   kProfileTheater0Json[];
extern const size_t kProfileTheater0JsonSize;

// ── CloudStorage INI files ────────────────────────────────────────────────────
extern const char   kCloudStorageDefaultEngineIni[];
extern const size_t kCloudStorageDefaultEngineIniSize;

extern const char   kCloudStorageDefaultGameIni[];
extern const size_t kCloudStorageDefaultGameIniSize;

extern const char   kCloudStorageDefaultInputIni[];
extern const size_t kCloudStorageDefaultInputIniSize;

extern const char   kCloudStorageDefaultRuntimeOptionsIni[];
extern const size_t kCloudStorageDefaultRuntimeOptionsIniSize;

// ── CloudDir binary assets ────────────────────────────────────────────────────
extern const uint8_t kCloudDirManifest[];
extern const size_t  kCloudDirManifestSize;

extern const uint8_t kCloudDirChunk[];
extern const size_t  kCloudDirChunkSize;

extern const char   kCloudDirFullIni[];
extern const size_t kCloudDirFullIniSize;

} // namespace Embeddium::EmbeddedAssets
