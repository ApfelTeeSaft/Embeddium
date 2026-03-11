#pragma once

namespace Embeddium::Initializer {

// Called from DllMain on a dedicated thread.
// Starts io_context, HTTP + WebSocket servers, installs hooks.
void Run();

// Called on DLL_PROCESS_DETACH — shuts down servers and hooks cleanly.
void Shutdown();

} // namespace Embeddium::Initializer
