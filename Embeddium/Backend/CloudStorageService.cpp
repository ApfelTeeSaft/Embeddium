#include "CloudStorageService.h"
#include "../Assets/AssetManager.h"
#include "../Utilities/HashUtils.h"
#include "../Utilities/StringUtils.h"

#include <Windows.h>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <chrono>
#include <iomanip>

namespace Embeddium {

namespace fs = std::filesystem;

static std::string NowIso() {
    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
    gmtime_s(&tm, &t);
    std::ostringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S.000Z");
    return ss.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// GetSystemFiles
// ─────────────────────────────────────────────────────────────────────────────
Json CloudStorageService::GetSystemFiles(const VersionInfo& ver) {
    // 9.40–10.40 returns 404 (caller must check this condition)
    if (ver.build >= 9.40f && ver.build <= 10.40f) return Json::array();

    Json arr = Json::array();
    std::string now = NowIso();

    for (const char* name : kSystemFiles) {
        std::string key  = std::string("CloudStorage/") + name;
        auto text = AssetManager::GetText(key);
        if (text.empty()) continue;

        arr.push_back({
            {"uniqueFilename", name},
            {"filename",       name},
            {"hash",           HashUtils::SHA1Hex(text)},
            {"hash256",        HashUtils::SHA256Hex(text)},
            {"length",         static_cast<int>(text.size())},
            {"contentType",    "application/octet-stream"},
            {"uploaded",       now},
            {"storageType",    "S3"},
            {"storageIds",     Json::object()},
            {"doNotCache",     true}
        });
    }

    return arr;
}

// ─────────────────────────────────────────────────────────────────────────────
// GetSystemFile
// ─────────────────────────────────────────────────────────────────────────────
std::string CloudStorageService::GetSystemFile(std::string_view filename,
                                                const VersionInfo& ver) {
    std::string key = "CloudStorage/" + std::string(filename);
    auto text = AssetManager::GetText(key);
    if (text.empty()) return {};

    std::string content(text);

    // Fixes kicks on 23+ — disable encryption
    if (filename == "DefaultEngine.ini" && ver.season >= 23) {
        content += "\n[ConsoleVariables]\nnet.AllowEncryption=0\n";
    }

    // Hotfix: prevent STW redirect bug on 17.50–19.30
    if (filename == "DefaultRuntimeOptions.ini" &&
        ver.build >= 17.50f && ver.build <= 19.30f) {
        content += "\nbLoadDirectlyIntoLobby=false\n";
    }

    return content;
}

// ─────────────────────────────────────────────────────────────────────────────
// ClientSettings helpers
// ─────────────────────────────────────────────────────────────────────────────
std::string CloudStorageService::GetClientSettingsPath(std::string_view cl) {
    // Use %LOCALAPPDATA%\EmbeddiumServer\ClientSettings\  if available,
    // else a temp folder.
    std::string base;
    char* localAppData = nullptr;
    size_t sz = 0;
    if (_dupenv_s(&localAppData, &sz, "LOCALAPPDATA") == 0 && localAppData) {
        base = std::string(localAppData) + "\\EmbeddiumServer\\ClientSettings";
        free(localAppData);
    } else {
        char* tmp = nullptr; size_t tmpSz = 0;
        if (_dupenv_s(&tmp, &tmpSz, "TEMP") == 0 && tmp) {
            base = std::string(tmp) + "\\EmbeddiumServer\\ClientSettings";
            free(tmp);
        } else {
            base = "C:\\Temp\\EmbeddiumServer\\ClientSettings";
        }
    }

    try { fs::create_directories(base); } catch (...) {}

    return base + "\\ClientSettings-" + std::string(cl) + ".Sav";
}

bool CloudStorageService::HasClientSettings(std::string_view cl) {
    return fs::exists(GetClientSettingsPath(cl));
}

std::string CloudStorageService::ReadClientSettings(std::string_view cl) {
    std::string path = GetClientSettingsPath(cl);
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

void CloudStorageService::WriteClientSettings(std::string_view cl,
                                               std::string_view data) {
    std::string path = GetClientSettingsPath(cl);
    std::ofstream f(path, std::ios::binary);
    f.write(data.data(), static_cast<std::streamsize>(data.size()));
}

// ─────────────────────────────────────────────────────────────────────────────
// GetUserFileList
// ─────────────────────────────────────────────────────────────────────────────
Json CloudStorageService::GetUserFileList(std::string_view accountId,
                                           std::string_view cl) {
    if (!HasClientSettings(cl)) return Json::array();

    std::string content = ReadClientSettings(cl);
    std::string now     = NowIso();

    return Json::array({
        {
            {"uniqueFilename", "ClientSettings.Sav"},
            {"filename",       "ClientSettings.Sav"},
            {"hash",           HashUtils::SHA1Hex(content)},
            {"hash256",        HashUtils::SHA256Hex(content)},
            {"length",         static_cast<int>(content.size())},
            {"contentType",    "application/octet-stream"},
            {"uploaded",       now},
            {"storageType",    "S3"},
            {"storageIds",     Json::object()},
            {"accountId",      std::string(accountId)},
            {"doNotCache",     true}
        }
    });
}

} // namespace Embeddium
