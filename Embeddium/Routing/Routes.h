#pragma once
#include "../HTTP/Router.h"

namespace Embeddium::Routes {

// Called from Initializer::Run() — registers all HTTP routes on the router
void RegisterAll(Router& router);

} // namespace Embeddium::Routes
