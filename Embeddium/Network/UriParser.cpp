#include "UriParser.h"
#include "../Utilities/StringUtils.h"
#include <algorithm>
#include <sstream>

namespace Embeddium {

// ─────────────────────────────────────────────────────────────────────────────
// Uri::Parse
// ─────────────────────────────────────────────────────────────────────────────
Uri Uri::Parse(std::string_view url) {
    Uri result;
    if (url.empty()) return result;

    // Separate query string
    size_t queryPos = url.find('?');
    std::string_view base = url.substr(0, queryPos);
    if (queryPos != std::string_view::npos) {
        result.QueryString = std::string(url.substr(queryPos)); // includes '?'
    }

    // Extract protocol
    size_t protoEnd = base.find("://");
    if (protoEnd != std::string_view::npos) {
        result.Protocol = std::string(base.substr(0, protoEnd));
        base = base.substr(protoEnd + 3);
    }

    // Extract host[:port] and path
    size_t pathStart = base.find('/');
    std::string_view hostPort = (pathStart != std::string_view::npos)
                                    ? base.substr(0, pathStart)
                                    : base;
    if (pathStart != std::string_view::npos) {
        result.Path = std::string(base.substr(pathStart));
    }

    // Split host:port
    size_t colon = hostPort.find(':');
    if (colon != std::string_view::npos) {
        result.Host = std::string(hostPort.substr(0, colon));
        result.Port = std::string(hostPort.substr(colon + 1));
    } else {
        result.Host = std::string(hostPort);
    }

    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Uri::CreateUri
// ─────────────────────────────────────────────────────────────────────────────
std::string Uri::CreateUri(std::string_view protocol, std::string_view host,
                            std::string_view port, std::string_view path,
                            std::string_view queryString) {
    std::string result;
    result.reserve(128);

    if (!protocol.empty()) {
        result += protocol;
        result += "://";
    }
    result += host;
    if (!port.empty()) {
        result += ':';
        result += port;
    }
    result += path;
    result += queryString;
    return result;
}

bool Uri::HostEndsWith(std::string_view suffix) const {
    return StringUtils::EndsWith(StringUtils::ToLower(Host),
                                  StringUtils::ToLower(suffix));
}

bool Uri::HostContains(std::string_view needle) const {
    return StringUtils::ContainsI(Host, needle);
}

bool Uri::PathContains(std::string_view needle) const {
    return StringUtils::Contains(Path, needle);
}

// ─────────────────────────────────────────────────────────────────────────────
// QueryParams
// ─────────────────────────────────────────────────────────────────────────────
QueryParams::QueryParams(std::string_view query) {
    // Strip leading '?'
    if (!query.empty() && query[0] == '?') query = query.substr(1);

    size_t start = 0;
    while (start < query.size()) {
        size_t amp = query.find('&', start);
        std::string_view pair = (amp == std::string_view::npos)
                                    ? query.substr(start)
                                    : query.substr(start, amp - start);

        size_t eq = pair.find('=');
        if (eq != std::string_view::npos) {
            std::string key   = StringUtils::UrlDecode(pair.substr(0, eq));
            std::string value = StringUtils::UrlDecode(pair.substr(eq + 1));
            params_.emplace(std::move(key), std::move(value));
        } else if (!pair.empty()) {
            params_.emplace(StringUtils::UrlDecode(pair), "");
        }

        start = (amp == std::string_view::npos) ? query.size() : amp + 1;
    }
}

std::string QueryParams::Get(std::string_view name, std::string_view def) const {
    auto it = params_.find(std::string(name));
    if (it == params_.end()) return std::string(def);
    return it->second;
}

bool QueryParams::Has(std::string_view name) const {
    return params_.count(std::string(name)) > 0;
}

std::vector<std::string> QueryParams::GetAll(std::string_view name) const {
    std::vector<std::string> result;
    auto range = params_.equal_range(std::string(name));
    for (auto it = range.first; it != range.second; ++it) {
        result.push_back(it->second);
    }
    return result;
}

} // namespace Embeddium
