#pragma once

#include <functional>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <optional>
#include "HttpRequest.h"
#include "HttpResponse.h"

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// RouteHandler
//   A handler receives a fully-populated HttpRequest (including route params)
//   and must return a fully-built HttpResponse.
// ─────────────────────────────────────────────────────────────────────────────
using RouteHandler = std::function<HttpResponse(HttpRequest&)>;

// ─────────────────────────────────────────────────────────────────────────────
// Router
//   Pattern-matching HTTP route registry.
//
//     /literal/path          — exact segment match
//     :paramName             — captures a single path segment into params
//     *                      — wildcard: matches one or more segments
//
//   Registration order matters — first matching route wins.
//
//   Method matching:
//     "GET" "POST" "PUT" "DELETE" "PATCH"  — exact method match
//     "ALL"                                 — matches any method
//
//   After Init() (registration), all Dispatch() calls are read-only and
//   thread-safe.
// ─────────────────────────────────────────────────────────────────────────────
class Router {
public:
    // Register a route. Method is case-insensitive.
    void Add(std::string method, std::string pattern, RouteHandler handler);

    // Convenience wrappers
    void Get   (std::string pattern, RouteHandler h) { Add("GET",    std::move(pattern), std::move(h)); }
    void Post  (std::string pattern, RouteHandler h) { Add("POST",   std::move(pattern), std::move(h)); }
    void Put   (std::string pattern, RouteHandler h) { Add("PUT",    std::move(pattern), std::move(h)); }
    void Delete(std::string pattern, RouteHandler h) { Add("DELETE", std::move(pattern), std::move(h)); }
    void Patch (std::string pattern, RouteHandler h) { Add("PATCH",  std::move(pattern), std::move(h)); }
    void All   (std::string pattern, RouteHandler h) { Add("ALL",    std::move(pattern), std::move(h)); }

    // Attempt to dispatch the request. Returns the handler's response on match.
    // Returns nullopt if no route matched (caller should send 404).
    std::optional<HttpResponse> Dispatch(HttpRequest& req) const;

    // Number of registered routes
    size_t RouteCount() const { return routes_.size(); }

private:
    // ── Internal route entry ──────────────────────────────────────────────
    struct PatternSegment {
        enum class Kind { Literal, Param, Wildcard };
        Kind        kind;
        std::string value; // literal text or param name
    };

    struct Route {
        std::string                  method;    // uppercase, or "ALL"
        std::string                  pattern;   // original for debugging
        std::vector<PatternSegment>  segments;
        bool                         trailingWildcard = false;
        RouteHandler                 handler;
    };

    std::vector<Route> routes_;

    // Parse a pattern string into segments
    static std::vector<PatternSegment> ParsePattern(std::string_view pattern);

    // Try to match a path against a route's segments.
    // On success, fills params. Returns true.
    static bool Match(const Route& route,
                       std::string_view path,
                       std::unordered_map<std::string, std::string>& params);
};

} // namespace Embeddium
