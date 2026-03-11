#pragma once
#include "../Utilities/JsonUtils.h"
#include <string_view>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// PrivacyStore
//   Holds the privacy settings object (privacy.json).
//   accountId is patched in per-request; optOutOfPublicLeaderboards can be
//   updated via the POST endpoint.
// ─────────────────────────────────────────────────────────────────────────────
class PrivacyStore {
public:
    static void Init();

    // Returns the privacy object with accountId injected
    static Json Get(std::string_view accountId);

    // Updates optOutOfPublicLeaderboards and returns the new object
    static Json SetOptOut(std::string_view accountId, bool optOut);

private:
    static Json sPrivacy_;
};

} // namespace Embeddium
