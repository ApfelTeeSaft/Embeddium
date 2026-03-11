#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <cstdint>

namespace Embeddium::HookManager {

// Initialize MinHook — must be called before Install().
void Init();

// Install a hook: Target → Detour. Stores original pointer in *Original.
// Returns true on success.
bool Install(void* target, void* detour, void** original);

// Enable all installed hooks.
void EnableAll();

// Disable + remove all installed hooks and uninitialize MinHook.
void Shutdown();

} // namespace Embeddium::HookManager
