#include "PrivacyStore.h"
#include "../Assets/AssetManager.h"

namespace Embeddium {

Json PrivacyStore::sPrivacy_;

void PrivacyStore::Init() {
    sPrivacy_ = JsonUtils::ParseSafe(AssetManager::GetJSON("privacy.json"));
}

Json PrivacyStore::Get(std::string_view accountId) {
    Json copy = sPrivacy_;
    copy["accountId"] = std::string(accountId);
    return copy;
}

Json PrivacyStore::SetOptOut(std::string_view accountId, bool optOut) {
    sPrivacy_["accountId"]                  = std::string(accountId);
    sPrivacy_["optOutOfPublicLeaderboards"] = optOut;
    return sPrivacy_;
}

} // namespace Embeddium
