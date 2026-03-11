#pragma once
#include "../Utilities/JsonUtils.h"
#include "VersionService.h"
#include <string>
#include <string_view>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// CloudStorageService
//   Handles /fortnite/api/cloudstorage/system* and
//           /fortnite/api/cloudstorage/user/* routes.
//
//   System files come from embedded CloudStorage/*.ini assets.
//   User ClientSettings are stored in the process's temp directory to allow
//   the game to save keybinds and settings between sessions.
// ─────────────────────────────────────────────────────────────────────────────
class CloudStorageService {
public:
    // Returns a JSON array of system cloud file descriptors
    static Json GetSystemFiles(const VersionInfo& ver);

    // Returns the content of a named system file (e.g. "DefaultEngine.ini").
    // Applies per-version patches (encryption fix, STW hotfixes).
    // Returns empty string_view if not found.
    static std::string GetSystemFile(std::string_view filename,
                                     const VersionInfo& ver);

    // Returns the ClientSettings file path for the given CL string.
    // Creates the directory if needed.
    static std::string GetClientSettingsPath(std::string_view cl);

    // Returns true if a ClientSettings.Sav file exists for the given CL.
    static bool HasClientSettings(std::string_view cl);

    // Reads raw bytes from the ClientSettings file. Returns empty on failure.
    static std::string ReadClientSettings(std::string_view cl);

    // Writes raw bytes to the ClientSettings file.
    static void WriteClientSettings(std::string_view cl,
                                    std::string_view data);

    // Returns JSON array with a single user file descriptor (ClientSettings).
    static Json GetUserFileList(std::string_view accountId,
                                 std::string_view cl);

private:
    static constexpr const char* kSystemFiles[] = {
        "DefaultEngine.ini",
        "DefaultGame.ini",
        "DefaultInput.ini",
        "DefaultRuntimeOptions.ini"
    };
};

} // namespace Embeddium
