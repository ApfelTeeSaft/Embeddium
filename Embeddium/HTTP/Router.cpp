#include "Router.h"
#include "../Core/Log.h"
#include "../Utilities/StringUtils.h"

namespace Embeddium {

std::vector<Router::PatternSegment> Router::ParsePattern(std::string_view pattern) {
    std::vector<PatternSegment> segments;

    if (!pattern.empty() && pattern[0] == '/') pattern = pattern.substr(1);

    auto parts = StringUtils::Split(pattern, '/');
    for (auto& part : parts) {
        if (part.empty()) continue;

        PatternSegment seg;
        if (part == "*") {
            seg.kind  = PatternSegment::Kind::Wildcard;
            seg.value = "*";
        } else if (!part.empty() && part[0] == ':') {
            seg.kind  = PatternSegment::Kind::Param;
            seg.value = part.substr(1);
        } else {
            seg.kind  = PatternSegment::Kind::Literal;
            seg.value = part;
        }
        segments.push_back(std::move(seg));
    }

    return segments;
}

void Router::Add(std::string method, std::string pattern, RouteHandler handler) {
    Route route;
    route.method  = StringUtils::ToUpper(method);
    route.pattern = pattern;
    route.handler = std::move(handler);

    // Non-slash-terminated trailing '*' means prefix match (e.g. "/api/versioncheck*")
    if (!pattern.empty() && pattern.back() == '*' &&
        (pattern.size() < 2 || pattern[pattern.size() - 2] != '/')) {
        route.trailingWildcard = true;
        pattern = pattern.substr(0, pattern.size() - 1);
    }

    route.segments = ParsePattern(pattern);

    if (!route.segments.empty() &&
        route.segments.back().kind == PatternSegment::Kind::Wildcard) {
        route.trailingWildcard = true;
    }

    routes_.push_back(std::move(route));
}

bool Router::Match(const Route& route,
                    std::string_view path,
                    std::unordered_map<std::string, std::string>& params) {
    params.clear();

    std::string_view p = path;
    if (!p.empty() && p[0] == '/') p = p.substr(1);

    auto pathParts = StringUtils::Split(p, '/');
    const auto& segs = route.segments;

    if (route.trailingWildcard) {
        size_t fixedCount = segs.size();
        if (!segs.empty() && segs.back().kind == PatternSegment::Kind::Wildcard)
            fixedCount = segs.size() - 1;

        if (pathParts.size() < fixedCount) return false;

        for (size_t i = 0; i < fixedCount; ++i) {
            const auto& seg = segs[i];
            if (seg.kind == PatternSegment::Kind::Literal) {
                if (!StringUtils::IEquals(pathParts[i], seg.value)) return false;
            } else if (seg.kind == PatternSegment::Kind::Param) {
                if (pathParts[i].empty()) return false;
                params[seg.value] = pathParts[i];
            }
        }

        if (!segs.empty() && segs.back().kind == PatternSegment::Kind::Wildcard) {
            std::string rest;
            for (size_t i = fixedCount; i < pathParts.size(); ++i) {
                if (!rest.empty()) rest += '/';
                rest += pathParts[i];
            }
            params["*"] = std::move(rest);
        }
        return true;
    }

    if (pathParts.size() != segs.size()) return false;

    for (size_t i = 0; i < segs.size(); ++i) {
        const auto& seg = segs[i];
        switch (seg.kind) {
        case PatternSegment::Kind::Literal:
            if (seg.value == "*") {
                params["*"] = pathParts[i];
            } else if (!StringUtils::IEquals(pathParts[i], seg.value)) {
                return false;
            }
            break;
        case PatternSegment::Kind::Param:
            if (pathParts[i].empty()) return false;
            params[seg.value] = pathParts[i];
            break;
        case PatternSegment::Kind::Wildcard:
            params["*"] = pathParts[i];
            break;
        }
    }

    return true;
}

std::optional<HttpResponse> Router::Dispatch(HttpRequest& req) const {
    std::string method     = StringUtils::ToUpper(std::string(req.Method()));
    std::string_view path  = req.Path();

    Log::Debug(method + " " + std::string(path));

    std::unordered_map<std::string, std::string> params;

    for (const auto& route : routes_) {
        if (route.method != "ALL" && route.method != method) continue;

        if (Match(route, path, params)) {
            req.SetParams(std::move(params));
            return route.handler(req);
        }
    }

    Log::Warn("404 " + method + " " + std::string(path));
    return std::nullopt;
}

} // namespace Embeddium
