#include "HttpRequest.h"
#include "../Utilities/StringUtils.h"
#include "../Utilities/JsonUtils.h"

namespace Embeddium {

HttpRequest::HttpRequest(BeastRequest req)
    : raw_(std::move(req))
    , query_("")
{
    // Extract method
    method_ = std::string(http::to_string(raw_.method()));

    // Decompose target into path + query
    std::string_view target(raw_.target());
    size_t qpos = target.find('?');
    if (qpos != std::string_view::npos) {
        path_        = std::string(target.substr(0, qpos));
        queryString_ = std::string(target.substr(qpos));
    } else {
        path_        = std::string(target);
        queryString_ = "";
    }

    // Reconstruct QueryParams
    query_ = QueryParams(queryString_);

    // Body
    body_ = raw_.body();
}

std::string HttpRequest::Header(std::string_view name) const {
    // Beast stores header names case-insensitively via their enum values.
    // For unknown names we must iterate.
    std::string lower = StringUtils::ToLower(name);
    for (auto const& field : raw_) {
        if (StringUtils::IEquals(field.name_string(), lower)) {
            return std::string(field.value());
        }
    }
    return "";
}

void HttpRequest::ParseCookies() const {
    if (cookies_.has_value()) return;
    cookies_.emplace();

    std::string cookieHeader = Header("cookie");
    if (cookieHeader.empty()) return;

    // Format: name=value; name2=value2
    auto pairs = StringUtils::Split(cookieHeader, ';');
    for (auto& pair : pairs) {
        pair = StringUtils::Trim(pair);
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key   = StringUtils::Trim(pair.substr(0, eq));
            std::string value = StringUtils::Trim(pair.substr(eq + 1));
            (*cookies_)[key] = value;
        }
    }
}

std::string HttpRequest::Cookie(std::string_view name) const {
    ParseCookies();
    auto it = cookies_->find(std::string(name));
    if (it == cookies_->end()) return "";
    return it->second;
}

Json HttpRequest::BodyJson() const {
    if (body_.empty()) return Json::object();
    return JsonUtils::ParseSafe(body_);
}

std::string HttpRequest::Query(std::string_view key, std::string_view def) const {
    return query_.Get(key, def);
}

std::string HttpRequest::Param(std::string_view name, std::string_view def) const {
    auto it = params_.find(std::string(name));
    if (it == params_.end()) return std::string(def);
    return it->second;
}

} // namespace Embeddium
