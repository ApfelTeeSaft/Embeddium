#include "ExitHook.h"
#include "HookManager.h"

#include "../Core/Log.h"

#include <string>
#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <cstdio>

namespace Embeddium::ExitHook {

static void UnsafeEnvironmentPopupStub(void*, unsigned __int8, __int64, char) {}
static void RequestExitWithStatusStub(bool, unsigned char) {}

// IDA-style "89 54 ? ..." pattern scanner over the main module .text
static uintptr_t SigScan(const char* sig) {
    HMODULE hMod = GetModuleHandleA(nullptr);
    if (!hMod) return 0;

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(hMod);
    auto* nt  = reinterpret_cast<IMAGE_NT_HEADERS*>(
        reinterpret_cast<uint8_t*>(hMod) + dos->e_lfanew);

    uintptr_t base = reinterpret_cast<uintptr_t>(hMod);
    uintptr_t size = nt->OptionalHeader.SizeOfImage;

    char patBytes[256] = {};
    char patMask[256]  = {};
    size_t len = 0;

    const char* p = sig;
    while (*p && len < sizeof(patBytes) - 1) {
        while (*p == ' ') ++p;
        if (!*p) break;
        if (*p == '?') {
            patBytes[len] = 0; patMask[len] = '?';
            ++len; ++p;
            if (*p == '?') ++p;
        } else {
            patBytes[len] = static_cast<char>(static_cast<uint8_t>(strtoul(p, nullptr, 16)));
            patMask[len]  = 'x';
            ++len; p += 2;
        }
    }

    for (uintptr_t i = 0; i < size - len; ++i) {
        bool ok = true;
        for (size_t j = 0; j < len && ok; ++j) {
            if (patMask[j] == 'x')
                ok = reinterpret_cast<uint8_t*>(base + i)[j] == static_cast<uint8_t>(patBytes[j]);
        }
        if (ok) return base + i;
    }
    return 0;
}

void Install() {
    // UnsafeEnvironmentPopup — multiple signatures across UE versions
    uintptr_t addrUEP = SigScan(
        "4C 8B DC 55 49 8D AB ? ? ? ? 48 81 EC ? ? ? ? 48 8B 05 ? ? ? ? "
        "48 33 C4 48 89 85 ? ? ? ? 49 89 73 F0 49 89 7B E8 48 8B F9 "
        "4D 89 63 E0 4D 8B E0 4D 89 6B D8");
    if (!addrUEP) {
        addrUEP = SigScan(
            "4C 8B DC 55 49 8D AB ? ? ? ? 48 81 EC ? ? ? ? 48 8B 05 "
            "? ? ? ? 48 33 C4 48 89 85 ? ? ? ?");
    }
    if (!addrUEP) {
        addrUEP = SigScan(
            "48 89 5C 24 ? 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 "
            "? ? ? ? 48 81 EC ? ? ? ? 48 8B 05 ? ? ? ? 48 33 C4 48 89 85 "
            "? ? ? ? 80 B9 ? ? ? ? ? 48 8B DA 48 8B F1");
    }

    if (addrUEP) {
        char buf[24];
        std::snprintf(buf, sizeof(buf), "0x%llX", (unsigned long long)addrUEP);
        Log::Info(std::string("ExitHook: UnsafeEnvironmentPopup at ") + buf);
        static void* origUEP = nullptr;
        HookManager::Install(reinterpret_cast<void*>(addrUEP),
                             reinterpret_cast<void*>(&UnsafeEnvironmentPopupStub),
                             &origUEP);
    } else {
        Log::Warn("ExitHook: UnsafeEnvironmentPopup not found (non-fatal)");
    }

    // RequestExitWithStatus — multiple signatures across UE versions
    uintptr_t addrREWS = SigScan(
        "48 89 5C 24 ? 57 48 83 EC 40 41 B9 ? ? ? ? 0F B6 F9 44 38 0D "
        "? ? ? ? 0F B6 DA 72 24 89 5C 24 30 48 8D 05 ? ? ? ? 89 7C 24 28 "
        "4C 8D 05 ? ? ? ? 33 D2 48 89 44 24 ? 33 C9 E8 ? ? ? ?");
    if (!addrREWS) {
        addrREWS = SigScan(
            "48 8B C4 48 89 58 18 88 50 10 88 48 08 57 48 83 EC 30");
    }
    if (!addrREWS) {
        addrREWS = SigScan(
            "4C 8B DC 49 89 5B 08 49 89 6B 10 49 89 73 18 49 89 7B 20 "
            "41 56 48 83 EC 30 80 3D ? ? ? ? ? 49 8B");
    }

    if (addrREWS) {
        char buf[24];
        std::snprintf(buf, sizeof(buf), "0x%llX", (unsigned long long)addrREWS);
        Log::Info(std::string("ExitHook: RequestExitWithStatus at ") + buf);
        static void* origREWS = nullptr;
        HookManager::Install(reinterpret_cast<void*>(addrREWS),
                             reinterpret_cast<void*>(&RequestExitWithStatusStub),
                             &origREWS);
    } else {
        Log::Warn("ExitHook: RequestExitWithStatus not found (non-fatal)");
    }
}

} // namespace Embeddium::ExitHook
