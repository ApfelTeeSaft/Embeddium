#pragma once

#define BOOST_BEAST_USE_STD_STRING_VIEW
#define BOOST_ASIO_NO_DEPRECATED
#include <boost/asio.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <memory>
#include <string>
#include "../HTTP/Router.h"

namespace Embeddium {

namespace asio  = boost::asio;
namespace beast = boost::beast;
namespace http  = beast::http;
using tcp       = asio::ip::tcp;

// ─────────────────────────────────────────────────────────────────────────────
// HttpServer
//   Async Boost.Beast HTTP server that listens on a given port and
//   dispatches incoming requests through the shared Router.
//
//   Threading model:
//     - Acceptor loop runs on io_context (any thread calling io.run()).
//     - Each accepted connection gets its own strand — all I/O and
//       dispatch for that connection serialises through the strand.
//     - The Router::Dispatch() call is read-only after startup — safe
//       to call from any thread simultaneously.
// ─────────────────────────────────────────────────────────────────────────────
class HttpServer {
public:
    // router must outlive the server.
    HttpServer(asio::io_context& io, unsigned short port, Router& router);

    // Start accepting connections. Non-blocking — returns immediately.
    void Start();

    // Stop accepting new connections.
    void Stop();

private:
    void DoAccept();

    asio::io_context&       io_;
    tcp::acceptor           acceptor_;
    Router&                 router_;
};

// ─────────────────────────────────────────────────────────────────────────────
// HttpSession
//   Handles a single HTTP client connection.
//   Lifetime managed entirely through shared_ptr.
// ─────────────────────────────────────────────────────────────────────────────
class HttpSession : public std::enable_shared_from_this<HttpSession> {
public:
    HttpSession(tcp::socket socket, Router& router);
    void Start();

private:
    void DoRead();
    void DoWrite(http::response<http::string_body> resp);

    beast::tcp_stream                           stream_;
    beast::flat_buffer                          buffer_;
    http::request<http::string_body>            req_;
    Router&                                     router_;
    asio::strand<asio::any_io_executor> strand_;
};

} // namespace Embeddium
