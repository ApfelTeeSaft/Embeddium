#pragma once

namespace Embeddium::ExitHook {

// Scan for and suppress UnsafeEnvironmentPopup / RequestExitWithStatus
// so the game cannot force-quit itself due to env checks.
// Non-fatal: logs failure but continues.
void Install();

} // namespace Embeddium::ExitHook
