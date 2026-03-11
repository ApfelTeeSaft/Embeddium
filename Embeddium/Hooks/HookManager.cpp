#include "HookManager.h"
#include "../vendor/MinHook/MinHook.h"

namespace Embeddium::HookManager {

void Init() {
    MH_Initialize();
}

bool Install(void* target, void* detour, void** original) {
    if (MH_CreateHook(target, detour, original) != MH_OK) return false;
    return MH_EnableHook(target) == MH_OK;
}

void EnableAll() {
    MH_EnableHook(MH_ALL_HOOKS);
}

void Shutdown() {
    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
}

} // namespace Embeddium::HookManager
