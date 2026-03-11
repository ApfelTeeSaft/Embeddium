#pragma once

#define BOOST_BEAST_USE_STD_STRING_VIEW
#include <boost/beast/http.hpp>
#include <boost/beast/core.hpp>

#include <string>
#include <string_view>
#include <span>
#include <cstdint>
#include "../Utilities/JsonUtils.h"

namespace Embeddium {

namespace beast = boost::beast;
namespace http  = beast::http;

// ─────────────────────────────────────────────────────────────────────────────
// HttpResponse
//   Builder for HTTP responses. All methods return *this for chaining.
//   Designed to be constructed per-request and consumed exactly once.
// ─────────────────────────────────────────────────────────────────────────────
class HttpResponse {
public:
    using BeastResponse = http::response<http::string_body>;

    HttpResponse();

    // ── Status ────────────────────────────────────────────────────────────
    HttpResponse& Status(unsigned code);

    // ── Content-Type helpers ──────────────────────────────────────────────
    // Send a JSON body (Content-Type: application/json)
    HttpResponse& Json(const Embeddium::Json& j);
    HttpResponse& Json(std::string_view jsonStr);

    // Send a plain-text body
    HttpResponse& Text(std::string_view text);

    // Send a raw binary body
    HttpResponse& Binary(std::span<const uint8_t> data,
                          std::string_view contentType = "application/octet-stream");
    HttpResponse& Binary(std::string_view data,
                          std::string_view contentType = "application/octet-stream");

    // Send empty body with 204 No Content
    HttpResponse& NoContent();

    // ── Header helpers ────────────────────────────────────────────────────
    HttpResponse& SetHeader(std::string_view name, std::string_view value);
    HttpResponse& SetCookie(std::string_view name, std::string_view value,
                             std::string_view path = "/");
    HttpResponse& ContentType(std::string_view type);

    // ── Epic-specific error response ──────────────────────────────────────
    static HttpResponse NotFound(std::string_view errorCode =
                                     "errors.com.embeddium.common.not_found",
                                  int numericCode = 1004);

    static HttpResponse EpicError(unsigned httpStatus,
                                   std::string_view errorCode,
                                   std::string_view message,
                                   int numericCode);

    // ── Serialise to Beast response (moves internal state) ────────────────
    BeastResponse Build();

    // Check if a body has been set
    bool HasBody() const { return !body_.empty() || status_ == 204; }

private:
    BeastResponse resp_;
    std::string   body_;
    unsigned      status_ = 200;
    bool          built_  = false;
};

} // namespace Embeddium
