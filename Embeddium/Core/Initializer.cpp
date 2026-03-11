#include "Initializer.h"
#include "Log.h"
#include "Config.h"
#include "../Assets/AssetManager.h"
#include "../Hooks/HookManager.h"
#include "../Hooks/CurlHook.h"
#include "../Hooks/ExitHook.h"
#include "../HTTP/Router.h"
#include "../Network/HttpServer.h"
#include "../Network/WebSocketServer.h"
#include "../Backend/AccountState.h"
#include "../Backend/FriendStore.h"
#include "../Backend/PrivacyStore.h"
#include "../Backend/ProfileStore.h"
#include "../Backend/ItemShopService.h"

namespace Embeddium::Routes {
    void RegisterAll(Router& router);
}
namespace Embeddium::XmppServer {
    void OnSession(WebSocketSession::Ptr session);
}
namespace Embeddium::MatchmakerServer {
    void OnSession(WebSocketSession::Ptr session);
}

#include <boost/asio.hpp>
#include <memory>
#include <thread>
#include <vector>
#include <atomic>
#include <cstring>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

namespace Embeddium::Initializer {

namespace asio = boost::asio;

namespace {

struct ServerState {
    asio::io_context                 io{4};
    Router                           router;
    std::unique_ptr<HttpServer>      httpServer;
    std::unique_ptr<WebSocketServer> wsServer;
    std::vector<std::thread>         threads;
    std::atomic<bool>                running{false};
};

static ServerState* gState = nullptr;

void WsSessionFactory(WebSocketSession::Ptr session) {
    std::string_view proto = session->Protocol();
    if (proto == "xmpp") {
        XmppServer::OnSession(std::move(session));
    } else {
        MatchmakerServer::OnSession(std::move(session));
    }
}

}

void Run() {
    // ── Logging ─────────────────────────────────────────────────────────────
    {
        const char* cmd = GetCommandLineA();
        Log::Init(cmd && std::strstr(cmd, "-console") != nullptr);
    }
    Log::Info("=== Embeddium starting ===");

    Log::Info("Waiting 2 s for game modules to settle...");
    Sleep(2000);
    Log::Info("Wait complete");

    Log::Debug("HookManager::Init — enter");
    HookManager::Init();
    Log::Info("HookManager::Init — ok");
    Sleep(50);

    Log::Debug("ExitHook::Install — enter");
    ExitHook::Install();
    Log::Info("ExitHook::Install — ok");
    Sleep(50);

    Log::Debug("CurlHook::Install — enter");
    bool curlOk = CurlHook::Install();
    Log::Info(std::string("CurlHook::Install — ") + (curlOk ? "ok" : "FAILED (URLs will not redirect)"));
    Sleep(50);

    Log::Debug("AssetManager::Init — enter");
    AssetManager::Init();
    Log::Info("AssetManager::Init — ok");

    Log::Debug("ConfigLoader::LoadEmbedded — enter");
    Config cfg = ConfigLoader::LoadEmbedded();
    Log::Info("Config loaded: displayName=\"" + cfg.displayName
              + "\" httpPort=" + std::to_string(Config::kHttpPort)
              + " wsPort="     + std::to_string(Config::kWsPort));

    Log::Debug("AccountState::Init — enter");
    AccountState::Init(cfg.displayName, cfg.bUseConfigDisplayName);
    Log::Info("AccountState::Init — ok");

    Log::Debug("FriendStore::Init — enter");
    FriendStore::Init();
    Log::Info("FriendStore::Init — ok");

    Log::Debug("PrivacyStore::Init — enter");
    PrivacyStore::Init();
    Log::Info("PrivacyStore::Init — ok");

    Log::Debug("ProfileStore::Init — enter");
    ProfileStore::Init(2, 2.0f);
    Log::Info("ProfileStore::Init — ok");

    Log::Debug("ItemShopService::Init — enter");
    ItemShopService::Init();
    Log::Info("ItemShopService::Init — ok");

    Log::Debug("ServerState — allocating");
    gState = new ServerState();
    Log::Info("ServerState — ok");

    Log::Debug("Routes::RegisterAll — enter");
    Routes::RegisterAll(gState->router);
    Log::Info("Routes::RegisterAll — ok (" + std::to_string(gState->router.RouteCount()) + " routes)");

    Log::Debug("HttpServer — creating on port " + std::to_string(Config::kHttpPort));
    gState->httpServer = std::make_unique<HttpServer>(
        gState->io,
        static_cast<unsigned short>(Config::kHttpPort),
        gState->router);
    Log::Info("HttpServer — created");

    Log::Debug("WebSocketServer — creating on port " + std::to_string(Config::kWsPort));
    gState->wsServer = std::make_unique<WebSocketServer>(
        gState->io,
        static_cast<unsigned short>(Config::kWsPort),
        WsSessionFactory);
    Log::Info("WebSocketServer — created");

    Log::Debug("HttpServer::Start — enter");
    gState->httpServer->Start();
    Log::Info("HttpServer::Start — ok (port " + std::to_string(Config::kHttpPort) + ")");

    Log::Debug("WebSocketServer::Start — enter");
    gState->wsServer->Start();
    Log::Info("WebSocketServer::Start — ok (port " + std::to_string(Config::kWsPort) + ")");

    gState->running = true;

    for (int i = 0; i < 4; ++i) {
        Log::Debug("Spawning io thread " + std::to_string(i));
        gState->threads.emplace_back([&io = gState->io, i]() {
            __try {
                io.run();
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                DWORD code = GetExceptionCode();
                char msg[80];
                wsprintfA(msg, "io thread %d crashed: 0x%08X", i, (unsigned)code);
                Log::Error(msg);
            }
        });
    }

    Log::Info("=== Embeddium ready — io_context running on 4 threads ===");
}

void Shutdown() {
    if (!gState) return;

    Log::Info("=== Embeddium shutting down ===");

    Log::Debug("WebSocketServer::Stop — enter");
    if (gState->wsServer)   gState->wsServer->Stop();
    Log::Info("WebSocketServer::Stop — ok");

    Log::Debug("HttpServer::Stop — enter");
    if (gState->httpServer) gState->httpServer->Stop();
    Log::Info("HttpServer::Stop — ok");

    Log::Debug("io_context::stop — enter");
    gState->io.stop();
    Log::Info("io_context::stop — ok");

    Log::Debug("Joining io threads...");
    for (auto& t : gState->threads)
        if (t.joinable()) t.join();
    Log::Info("All io threads joined");

    Log::Debug("HookManager::Shutdown — enter");
    HookManager::Shutdown();
    Log::Info("HookManager::Shutdown — ok");

    delete gState;
    gState = nullptr;

    Log::Info("=== Shutdown complete ===");
    Log::Shutdown();
}

} // namespace Embeddium::Initializer
