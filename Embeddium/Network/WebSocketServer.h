#pragma once

#define BOOST_BEAST_USE_STD_STRING_VIEW
#define BOOST_ASIO_NO_DEPRECATED
#include <boost/asio.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>

#include <memory>
#include <functional>
#include <string>
#include <string_view>

namespace Embeddium {

namespace asio      = boost::asio;
namespace beast     = boost::beast;
namespace websocket = beast::websocket;
using tcp           = asio::ip::tcp;

// ─────────────────────────────────────────────────────────────────────────────
// WebSocketSession
//   A single accepted WebSocket connection.
//   The concrete session type (XMPP or Matchmaker) is chosen by the
//   factory callback based on the Sec-WebSocket-Protocol header.
//
//   Lifetime: managed by shared_ptr.
//   Threading: each session is strand-serialised — no mutexes.
// ─────────────────────────────────────────────────────────────────────────────
class WebSocketSession : public std::enable_shared_from_this<WebSocketSession> {
public:
    using Ptr = std::shared_ptr<WebSocketSession>;

    WebSocketSession(tcp::socket socket, asio::io_context& io);

    // Begin the WebSocket handshake, then call the provided factory to set up
    // message handling. Called once by WebSocketServer.
    void Start(std::function<void(Ptr)> onConnected);

    // Send a text message asynchronously (strand-safe, queued).
    void SendText(std::string msg);

    // Send a binary message asynchronously.
    void SendBinary(std::string msg);

    // Close the connection gracefully.
    void Close();

    // Returns the negotiated subprotocol (e.g. "xmpp")
    std::string_view Protocol() const { return protocol_; }

    // Returns true if this session is still open
    bool IsOpen() const { return ws_.is_open(); }

    // Unique session ID (assigned by WebSocketServer at accept time)
    uint64_t Id() const { return id_; }
    void SetId(uint64_t id) { id_ = id; }

    // Set the message handler — called on every incoming text frame.
    void SetMessageHandler(std::function<void(std::string_view)> handler) {
        onMessage_ = std::move(handler);
    }

    // Set the close handler — called when the connection is closed.
    void SetCloseHandler(std::function<void()> handler) {
        onClose_ = std::move(handler);
    }

private:
    void DoHandshake(std::function<void(Ptr)> onConnected);
    void DoRead();
    void DoWrite();

    websocket::stream<beast::tcp_stream>         ws_;
    asio::strand<asio::io_context::executor_type> strand_;
    beast::flat_buffer                            readBuf_;
    std::vector<std::string>                      writeQueue_;
    bool                                          writing_ = false;
    std::string                                   protocol_;
    uint64_t                                      id_      = 0;

    std::function<void(std::string_view)> onMessage_;
    std::function<void()>                 onClose_;
};

// ─────────────────────────────────────────────────────────────────────────────
// WebSocketServer
//   Accepts TCP connections on a port and upgrades them to WebSocket.
//   Routes each accepted connection to either XmppClient or MatchmakerSession
//   based on the Sec-WebSocket-Protocol header.
//
//   The session factory callback is set by Initializer after both XMPP
//   and Matchmaker implementations are constructed.
// ─────────────────────────────────────────────────────────────────────────────
class WebSocketServer {
public:
    // factory is called with each new WebSocketSession immediately after
    // the WebSocket handshake completes.
    using SessionFactory = std::function<void(WebSocketSession::Ptr)>;

    WebSocketServer(asio::io_context& io, unsigned short port,
                    SessionFactory factory);

    void Start();
    void Stop();

private:
    void DoAccept();

    asio::io_context& io_;
    tcp::acceptor     acceptor_;
    SessionFactory    factory_;
    uint64_t          nextId_ = 1;
};

} // namespace Embeddium
