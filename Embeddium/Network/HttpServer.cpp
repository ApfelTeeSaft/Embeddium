#include "HttpServer.h"
#include "../HTTP/HttpRequest.h"
#include "../HTTP/HttpResponse.h"
#include "../Core/Log.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// HttpServer
// ─────────────────────────────────────────────────────────────────────────────
HttpServer::HttpServer(asio::io_context& io, unsigned short port, Router& router)
    : io_(io)
    , acceptor_(io, tcp::endpoint(tcp::v4(), port))
    , router_(router)
{
    // Enable port reuse so restart doesn't get EADDRINUSE for a bit
    acceptor_.set_option(asio::socket_base::reuse_address(true));
}

void HttpServer::Start() {
    DoAccept();
}

void HttpServer::Stop() {
    beast::error_code ec;
    acceptor_.close(ec);
}

void HttpServer::DoAccept() {
    acceptor_.async_accept(
        asio::make_strand(io_),
        [this](beast::error_code ec, tcp::socket socket) {
            if (!ec) {
                Log::Debug("HTTP: connection accepted");
                std::make_shared<HttpSession>(std::move(socket), router_)->Start();
            }
            // Keep accepting if the acceptor is still open
            if (acceptor_.is_open()) {
                DoAccept();
            }
        }
    );
}

// ─────────────────────────────────────────────────────────────────────────────
// HttpSession
// ─────────────────────────────────────────────────────────────────────────────
HttpSession::HttpSession(tcp::socket socket, Router& router)
    : stream_(std::move(socket))
    , router_(router)
    , strand_(stream_.get_executor())
{
}

void HttpSession::Start() {
    DoRead();
}

void HttpSession::DoRead() {
    req_ = {};
    stream_.expires_after(std::chrono::seconds(30));

    http::async_read(stream_, buffer_, req_,
        asio::bind_executor(strand_,
            [self = shared_from_this()](beast::error_code ec, std::size_t) {
                if (ec) return; // connection closed or error — just let session die

                // Build our request wrapper
                HttpRequest req(std::move(self->req_));

                // Dispatch through the router
                auto result = self->router_.Dispatch(req);

                HttpResponse resp;
                if (result.has_value()) {
                    resp = std::move(*result);
                } else {
                    resp = HttpResponse::NotFound();
                }

                self->DoWrite(resp.Build());
            }
        )
    );
}

void HttpSession::DoWrite(http::response<http::string_body> resp) {
    // Keep-alive from request
    resp.keep_alive(false);

    auto sp = std::make_shared<http::response<http::string_body>>(std::move(resp));

    http::async_write(stream_, *sp,
        asio::bind_executor(strand_,
            [self = shared_from_this(), sp](beast::error_code ec, std::size_t) {
                // Graceful shutdown
                beast::error_code shutdownEc;
                self->stream_.socket().shutdown(tcp::socket::shutdown_send, shutdownEc);
                // Connection cleanup happens automatically when shared_ptr goes out of scope
            }
        )
    );
}

} // namespace Embeddium
