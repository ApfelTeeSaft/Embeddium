#pragma once
#include <string>
#include <string_view>
#include <span>
#include <cstdint>
#include <unordered_map>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// AssetManager
//   Provides runtime lookup of assets embedded directly into the DLL binary.
//
//   All assets are registered at startup from EmbeddedAssets.cpp.
//   After registration, all access is read-only.
//
//   Usage:
//     std::string_view json = AssetManager::GetJSON("catalog.json");
//     std::string_view text = AssetManager::GetText("config.ini");
//     auto bytes            = AssetManager::GetBinary("embeddiumServer.manifest");
// ─────────────────────────────────────────────────────────────────────────────
class AssetManager {
public:
    // Initialize: register all embedded assets. Called once from Initializer.
    // After Init() returns, all Get* calls are thread-safe (read-only).
    static void Init();

    // Get a JSON asset by filename (e.g. "catalog.json", "Athena/motd.json").
    // Returns an empty string_view if the asset is not found.
    static std::string_view GetJSON(std::string_view name);

    // Get a text asset by filename (e.g. "config.ini", "DefaultEngine.ini").
    // Returns an empty string_view if the asset is not found.
    static std::string_view GetText(std::string_view name);

    // Get a binary asset by filename (e.g. "embeddiumServer.manifest").
    // Returns an empty span if the asset is not found.
    static std::span<const uint8_t> GetBinary(std::string_view name);

    // Returns true if any asset with the given name is registered.
    static bool Has(std::string_view name);

private:
    // Key: filename (relative path from asset root, e.g. "Athena/motd.json")
    // Value: pointer + size into compile-time static storage
    static std::unordered_map<std::string, std::string_view> sTextAssets;
    static std::unordered_map<std::string,
                              std::span<const uint8_t>>      sBinaryAssets;

    static void RegisterText(std::string name, const char* data, size_t size);
    static void RegisterBinary(std::string name, const uint8_t* data, size_t size);
};

} // namespace Embeddium
