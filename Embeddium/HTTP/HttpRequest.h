#pragma once

// Boost.Beast / Asio
#define BOOST_BEAST_USE_STD_STRING_VIEW
#include <boost/beast/http.hpp>
#include <boost/beast/core.hpp>

#include <string>
#include <string_view>
#include <unordered_map>
#include <optional>
#include "../Network/UriParser.h"
#include "../Utilities/JsonUtils.h"

namespace Embeddium {

namespace beast = boost::beast;
namespace http  = beast::http;

// ─────────────────────────────────────────────────────────────────────────────
// HttpRequest
//   Wraps a Boost.Beast HTTP request and provides ergonomic accessors
//   matching the patterns used throughout the route handlers.
//
//   Immutable after construction.
// ─────────────────────────────────────────────────────────────────────────────
class HttpRequest {
public:
    using BeastRequest = http::request<http::string_body>;

    explicit HttpRequest(BeastRequest req);

    // HTTP method as string: "GET", "POST", "PUT", "DELETE", "PATCH", "ALL"
    std::string_view Method() const { return method_; }

    // Full raw path, e.g. "/fortnite/api/game/v2/profile/abc/client/QueryProfile"
    std::string_view Path() const { return path_; }

    // Raw query string including leading '?', e.g. "?profileId=athena&rvn=5"
    std::string_view QueryString() const { return queryString_; }

    // Parsed query parameters — full map
    const QueryParams& Query() const { return query_; }

    // Lookup a single query parameter by name. Returns def ("") if absent.
    std::string Query(std::string_view key, std::string_view def = "") const;

    // Header value by name (case-insensitive). Returns "" if absent.
    std::string Header(std::string_view name) const;

    // User-Agent header shorthand
    std::string UserAgent() const { return Header("user-agent"); }

    // Accept-Language header shorthand
    std::string AcceptLanguage() const { return Header("accept-language"); }

    // Cookie value by name. Returns "" if absent.
    std::string Cookie(std::string_view name) const;

    // Raw request body
    std::string_view Body() const { return body_; }

    // Parse body as JSON. Returns empty object on failure or empty body.
    Json BodyJson() const;

    // Route parameters extracted by the Router (e.g. :accountId → value).
    // Set by Router before calling the handler.
    const std::unordered_map<std::string, std::string>& Params() const {
        return params_;
    }
    std::string Param(std::string_view name, std::string_view def = "") const;

    // Allows Router to inject matched path parameters
    void SetParams(std::unordered_map<std::string, std::string> p) {
        params_ = std::move(p);
    }

    // Original Beast request (for low-level access if needed)
    const BeastRequest& Raw() const { return raw_; }

private:
    BeastRequest raw_;
    std::string  method_;
    std::string  path_;
    std::string  queryString_;
    QueryParams  query_;
    std::string  body_;

    // Parsed cookies (lazy — built on first Cookie() call)
    mutable std::optional<std::unordered_map<std::string,std::string>> cookies_;

    std::unordered_map<std::string, std::string> params_;

    void ParseCookies() const;
};

} // namespace Embeddium
