#pragma once
#include <string>
#include <string_view>
#include <atomic>
#include <memory>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// AccountState
//   Holds the "current account" display name.
//
//   Write model: written exactly once — on the first OAuth token request
//   (when the game logs in).  After that it is read-only.
//
//   Thread safety: uses an atomic shared_ptr so the initial write and all
//   subsequent reads are race-free.
// ─────────────────────────────────────────────────────────────────────────────
class AccountState {
public:
    // Initialise with the display name from config (may be overridden at login)
    static void Init(std::string configDisplayName, bool useConfigName);

    // Called at login time — sets the display name from the provided value
    // unless bUseConfigDisplayName was true at Init time.
    // Strips @domain if present.
    static void SetFromLogin(std::string_view raw);

    // Returns the current display name (never empty after Init)
    static std::string Get();

    // Returns a fixed "account ID" for this session (same as display name
    static std::string GetAccountId() { return Get(); }

private:
    static std::atomic<std::shared_ptr<std::string>> sDisplayName_;
    static std::atomic<bool>                          sUseConfig_;
};

} // namespace Embeddium
