#include "WebSocketServer.h"
#include "../Core/Log.h"

#include <boost/beast/http.hpp>

namespace Embeddium {

namespace http = beast::http;

// ─────────────────────────────────────────────────────────────────────────────
// WebSocketSession
// ─────────────────────────────────────────────────────────────────────────────

WebSocketSession::WebSocketSession(tcp::socket socket, asio::io_context& io)
    : ws_(std::move(socket))
    , strand_(asio::make_strand(io))
{
}

void WebSocketSession::Start(std::function<void(Ptr)> onConnected) {
    // Move onto the strand for all subsequent operations
    asio::dispatch(strand_,
        [self = shared_from_this(), cb = std::move(onConnected)]() mutable {
            self->DoHandshake(std::move(cb));
        });
}

void WebSocketSession::DoHandshake(std::function<void(Ptr)> onConnected) {
    // Allow any subprotocol — we'll read what was negotiated after the handshake
    ws_.set_option(websocket::stream_base::decorator(
        [this](websocket::response_type& res) {
            // Echo back the first requested subprotocol so the client is happy
            auto it = res.find(http::field::sec_websocket_protocol);
            (void)it; // May not be present
        }));

    // We need to read the HTTP upgrade request first to capture the
    // Sec-WebSocket-Protocol header, then finish the handshake manually.
    // Beast's async_accept with a handler gives us the request.
    auto req = std::make_shared<http::request<http::string_body>>();

    http::async_read(ws_.next_layer(), readBuf_, *req,
        asio::bind_executor(strand_,
            [self = shared_from_this(), req, cb = std::move(onConnected)]
            (beast::error_code ec, std::size_t) mutable {
                if (ec) return;

                // Capture the negotiated subprotocol
                auto proto = req->find(http::field::sec_websocket_protocol);
                if (proto != req->end()) {
                    // Take the first value (before any comma)
                    std::string_view sv = proto->value();
                    auto comma = sv.find(',');
                    self->protocol_ = std::string(sv.substr(0, comma));
                    // trim whitespace
                    while (!self->protocol_.empty() && self->protocol_.front() == ' ')
                        self->protocol_.erase(self->protocol_.begin());
                    while (!self->protocol_.empty() && self->protocol_.back() == ' ')
                        self->protocol_.pop_back();
                }

                // Complete the WebSocket handshake, echoing back the subprotocol
                self->ws_.async_accept(*req,
                    asio::bind_executor(self->strand_,
                        [self, cb = std::move(cb)](beast::error_code ec2) mutable {
                            if (ec2) return;

                            // If there was a subprotocol, confirm it in the
                            // response decorator (already negotiated above).
                            // Notify the factory.
                            cb(self);

                            // Begin reading messages
                            self->DoRead();
                        }));
            }));
}

void WebSocketSession::DoRead() {
    ws_.async_read(readBuf_,
        asio::bind_executor(strand_,
            [self = shared_from_this()](beast::error_code ec, std::size_t) {
                if (ec) {
                    // Connection closed or error
                    if (self->onClose_) self->onClose_();
                    return;
                }

                // Deliver the message
                if (self->onMessage_) {
                    auto data = beast::buffers_to_string(self->readBuf_.data());
                    self->readBuf_.consume(self->readBuf_.size());
                    self->onMessage_(data);
                } else {
                    self->readBuf_.consume(self->readBuf_.size());
                }

                // Continue reading
                self->DoRead();
            }));
}

void WebSocketSession::DoWrite() {
    if (writeQueue_.empty()) {
        writing_ = false;
        return;
    }

    ws_.async_write(asio::buffer(writeQueue_.front()),
        asio::bind_executor(strand_,
            [self = shared_from_this()](beast::error_code ec, std::size_t) {
                if (ec) {
                    if (self->onClose_) self->onClose_();
                    return;
                }
                self->writeQueue_.erase(self->writeQueue_.begin());
                self->DoWrite();
            }));
}

void WebSocketSession::SendText(std::string msg) {
    asio::dispatch(strand_,
        [self = shared_from_this(), m = std::move(msg)]() mutable {
            if (!self->ws_.is_open()) return;
            self->writeQueue_.push_back(std::move(m));
            if (!self->writing_) {
                self->writing_ = true;
                self->ws_.text(true);
                self->DoWrite();
            }
        });
}

void WebSocketSession::SendBinary(std::string msg) {
    asio::dispatch(strand_,
        [self = shared_from_this(), m = std::move(msg)]() mutable {
            if (!self->ws_.is_open()) return;
            self->writeQueue_.push_back(std::move(m));
            if (!self->writing_) {
                self->writing_ = true;
                self->ws_.binary(true);
                self->DoWrite();
            }
        });
}

void WebSocketSession::Close() {
    asio::dispatch(strand_,
        [self = shared_from_this()]() {
            if (!self->ws_.is_open()) return;
            self->ws_.async_close(websocket::close_code::normal,
                asio::bind_executor(self->strand_,
                    [self](beast::error_code) {
                        if (self->onClose_) self->onClose_();
                    }));
        });
}

// ─────────────────────────────────────────────────────────────────────────────
// WebSocketServer
// ─────────────────────────────────────────────────────────────────────────────

WebSocketServer::WebSocketServer(asio::io_context& io, unsigned short port,
                                 SessionFactory factory)
    : io_(io)
    , acceptor_(io, tcp::endpoint(tcp::v4(), port))
    , factory_(std::move(factory))
{
    acceptor_.set_option(asio::socket_base::reuse_address(true));
}

void WebSocketServer::Start() {
    DoAccept();
}

void WebSocketServer::Stop() {
    beast::error_code ec;
    acceptor_.close(ec);
}

void WebSocketServer::DoAccept() {
    acceptor_.async_accept(
        asio::make_strand(io_),
        [this](beast::error_code ec, tcp::socket socket) {
            if (!ec) {
                auto session = std::make_shared<WebSocketSession>(
                    std::move(socket), io_);
                session->SetId(nextId_++);
                Log::Debug("WS: connection accepted, id=" + std::to_string(session->Id()));
                session->Start(factory_);
            }
            // Keep accepting even on error (unless acceptor is closed)
            if (acceptor_.is_open()) DoAccept();
        });
}

} // namespace Embeddium
