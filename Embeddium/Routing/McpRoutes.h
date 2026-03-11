#pragma once
#include "../HTTP/Router.h"

namespace Embeddium::McpRoutes {

// Registers all MCP (profile) routes into the given router.
// Called from Routes::RegisterAll after all stateless routes.
void RegisterAll(Router& router);

} // namespace Embeddium::McpRoutes
