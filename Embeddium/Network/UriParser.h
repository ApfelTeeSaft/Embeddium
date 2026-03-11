#pragma once
#include <string>
#include <string_view>
#include <unordered_map>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Uri
//   Parsed representation of a URL.
//   Used by the curl hook to inspect and rewrite URLs, and by the HTTP
//   server to extract path + query components from incoming requests.
// ─────────────────────────────────────────────────────────────────────────────
struct Uri {
    std::string Protocol;      // e.g. "http"
    std::string Host;          // e.g. "account-public-service-prod.ol.epicgames.com"
    std::string Port;          // e.g. "443" (may be empty)
    std::string Path;          // e.g. "/account/api/public/account"
    std::string QueryString;   // e.g. "?accountId=abc" (includes leading '?')

    // Parse a full URL into components.
    static Uri Parse(std::string_view url);

    // Reconstruct a URL from components.
    static std::string CreateUri(std::string_view protocol,
                                  std::string_view host,
                                  std::string_view port,
                                  std::string_view path,
                                  std::string_view queryString);

    // Returns true if the host ends with the given suffix (case-insensitive).
    bool HostEndsWith(std::string_view suffix) const;

    // Returns true if the host contains the given substring (case-insensitive).
    bool HostContains(std::string_view needle) const;

    // Returns true if the path contains the given substring (case-sensitive).
    bool PathContains(std::string_view needle) const;
};

// ─────────────────────────────────────────────────────────────────────────────
// QueryParams
//   Simple parser for URL query strings.
//   e.g. "?accountId=abc&foo=bar" → { "accountId": "abc", "foo": "bar" }
// ─────────────────────────────────────────────────────────────────────────────
class QueryParams {
public:
    // Parse a query string (with or without leading '?').
    explicit QueryParams(std::string_view query);

    // Get a single value by name. Returns "" if not found.
    std::string Get(std::string_view name, std::string_view def = "") const;

    // Returns true if the named key exists.
    bool Has(std::string_view name) const;

    // Returns all values for a given name (e.g. ?accountId=a&accountId=b).
    std::vector<std::string> GetAll(std::string_view name) const;

    const std::unordered_multimap<std::string, std::string>& All() const {
        return params_;
    }

private:
    std::unordered_multimap<std::string, std::string> params_;
};

} // namespace Embeddium
