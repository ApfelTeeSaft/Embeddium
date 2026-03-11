#pragma once
#include <string_view>

namespace Embeddium::Log {

// Call once at startup. If allocConsole is true, opens a Windows console
// window for the process (used when the game is launched with -console).
// Always writes to Embeddium.log alongside the host executable.
// OutputDebugStringA output is always emitted regardless of allocConsole.
void Init(bool allocConsole);

// Flush and close the log file. Call from Initializer::Shutdown().
void Shutdown();

void Info (std::string_view msg);
void Warn (std::string_view msg);
void Error(std::string_view msg);
void Debug(std::string_view msg);

} // namespace Embeddium::Log
