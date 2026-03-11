#include "../Network/WebSocketServer.h"
#include "../Core/Config.h"
#include "../Core/Log.h"
#include "../Utilities/JsonUtils.h"
#include "../Utilities/UuidGenerator.h"

#include <memory>
#include <string>
#include <functional>
#include <thread>
#include <chrono>

// Drives the Fortnite matchmaking state machine over WebSocket.
// States sent to client: Waiting -> Queued -> SessionAssignment
// After SessionAssignment the game connects to gameServerIp:gameServerPort.

namespace Embeddium::MatchmakerServer {

namespace {

struct MmState {
    WebSocketSession::Ptr ws;
    std::string           gameIp;
    int                   gamePort;

    explicit MmState(WebSocketSession::Ptr s) : ws(std::move(s)) {
        Config cfg = ConfigLoader::LoadEmbedded();
        gameIp   = cfg.gameServerIp;
        gamePort = cfg.gameServerPort;
        Log::Debug("Matchmaker: session #" + std::to_string(ws->Id()) + " connected");
    }

    void Send(const Json& j) { ws->SendText(j.dump()); }

    void OnMessage(std::shared_ptr<MmState> self, const std::string& raw) {
        Json msg = JsonUtils::ParseSafe(raw);
        if (!msg.is_object()) return;

        std::string name = msg.value("name", "");
        if (name != "StatusUpdate") return;

        auto& payload = msg["payload"];
        if (!payload.is_object()) return;

        std::string state = payload.value("state", "");
        if (state != "Initialize") return;

        Log::Debug("Matchmaker: Initialize -> Waiting");
        Send({{"name","StatusUpdate"},{"payload",{
            {"state","Waiting"},
            {"totalPlayers",1},
            {"connectedPlayers",1}
        }}});

        // Advance through states on a detached thread
        std::weak_ptr<MmState> weak(self);
        std::thread([weak]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));

            auto s = weak.lock();
            if (!s) return;

            std::string ticketId = UuidGenerator::MakeIDNoDashes();
            std::string matchId  = UuidGenerator::MakeIDNoDashes();

            Log::Debug("Matchmaker: Waiting -> Queued");
            s->Send({{"name","StatusUpdate"},{"payload",{
                {"state","Queued"},
                {"ticketId",ticketId},
                {"estimatedWaitSec",1},
                {"status",Json::object()}
            }}});

            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            s = weak.lock();
            if (!s) return;

            Log::Debug("Matchmaker: Queued -> SessionAssignment (server: "
                       + s->gameIp + ":" + std::to_string(s->gamePort) + ")");
            s->Send({{"name","StatusUpdate"},{"payload",{
                {"state","SessionAssignment"},
                {"matchId",matchId},
                {"sessionId",matchId}
            }}});

            // Let the client read the assignment before we close
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
            s = weak.lock();
            if (s) s->ws->Close();
        }).detach();
    }
};

}

void OnSession(WebSocketSession::Ptr session) {
    auto state = std::make_shared<MmState>(session);

    session->SetMessageHandler([state](std::string_view msg) mutable {
        state->OnMessage(state, std::string(msg));
    });

    session->SetCloseHandler([state]() { (void)state; });
}

} // namespace Embeddium::MatchmakerServer
