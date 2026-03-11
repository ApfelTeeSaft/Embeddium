#pragma once

namespace Embeddium::CurlHook {

// Scan game memory for curl_easy_setopt, install the detour.
// Returns true if the hook was successfully installed.
bool Install();

} // namespace Embeddium::CurlHook
