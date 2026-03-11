#include "AccountState.h"
#include "../Utilities/StringUtils.h"

namespace Embeddium {

std::atomic<std::shared_ptr<std::string>> AccountState::sDisplayName_{
    std::make_shared<std::string>("Embeddium")};
std::atomic<bool> AccountState::sUseConfig_{false};

void AccountState::Init(std::string configDisplayName, bool useConfigName) {
    // Strip @domain from config name just in case
    auto at = configDisplayName.find('@');
    if (at != std::string::npos) configDisplayName = configDisplayName.substr(0, at);

    sUseConfig_.store(useConfigName, std::memory_order_release);
    sDisplayName_.store(
        std::make_shared<std::string>(std::move(configDisplayName)),
        std::memory_order_release);
}

void AccountState::SetFromLogin(std::string_view raw) {
    // If bUseConfigDisplayName is true, ignore the login value
    if (sUseConfig_.load(std::memory_order_acquire)) return;

    std::string name(raw);
    // Strip @domain suffix
    auto at = name.find('@');
    if (at != std::string::npos) name = name.substr(0, at);
    if (name.empty()) name = "Embeddium";

    sDisplayName_.store(
        std::make_shared<std::string>(std::move(name)),
        std::memory_order_release);
}

std::string AccountState::Get() {
    auto ptr = sDisplayName_.load(std::memory_order_acquire);
    return ptr ? *ptr : "Embeddium";
}

} // namespace Embeddium
