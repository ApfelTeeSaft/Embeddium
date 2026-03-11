#include "HttpResponse.h"

namespace Embeddium {

HttpResponse::HttpResponse() {
    resp_.version(11); // HTTP/1.1
    resp_.keep_alive(false);
    resp_.set(http::field::server, "Embeddium/1.0");
}

HttpResponse& HttpResponse::Status(unsigned code) {
    status_ = code;
    return *this;
}

HttpResponse& HttpResponse::ContentType(std::string_view type) {
    resp_.set(http::field::content_type, type);
    return *this;
}

HttpResponse& HttpResponse::Json(const Embeddium::Json& j) {
    body_ = j.dump();
    resp_.set(http::field::content_type, "application/json");
    return *this;
}

HttpResponse& HttpResponse::Json(std::string_view jsonStr) {
    body_ = std::string(jsonStr);
    resp_.set(http::field::content_type, "application/json");
    return *this;
}

HttpResponse& HttpResponse::Text(std::string_view text) {
    body_ = std::string(text);
    resp_.set(http::field::content_type, "text/plain");
    return *this;
}

HttpResponse& HttpResponse::Binary(std::span<const uint8_t> data,
                                     std::string_view contentType) {
    body_.assign(reinterpret_cast<const char*>(data.data()), data.size());
    resp_.set(http::field::content_type, contentType);
    return *this;
}

HttpResponse& HttpResponse::Binary(std::string_view data,
                                     std::string_view contentType) {
    body_ = std::string(data);
    resp_.set(http::field::content_type, contentType);
    return *this;
}

HttpResponse& HttpResponse::NoContent() {
    status_ = 204;
    body_.clear();
    return *this;
}

HttpResponse& HttpResponse::SetHeader(std::string_view name, std::string_view value) {
    resp_.set(std::string(name), value);
    return *this;
}

HttpResponse& HttpResponse::SetCookie(std::string_view name, std::string_view value,
                                        std::string_view path) {
    std::string cookie(name);
    cookie += "=";
    cookie += value;
    cookie += "; Path=";
    cookie += path;
    resp_.set(http::field::set_cookie, cookie);
    return *this;
}

// ── Static factory ────────────────────────────────────────────────────────────

HttpResponse HttpResponse::NotFound(std::string_view errorCode, int numericCode) {
    HttpResponse r;
    r.status_ = 404;

    Embeddium::Json j;
    j["errorCode"]       = std::string(errorCode);
    j["errorMessage"]    = "Sorry the resource you were trying to find could not be found";
    j["numericErrorCode"] = numericCode;
    j["originatingService"] = "any";
    j["intent"]          = "prod";

    r.body_ = j.dump();
    r.resp_.set(http::field::content_type, "application/json");
    r.resp_.set("X-Epic-Error-Name", errorCode);
    r.resp_.set("X-Epic-Error-Code", std::to_string(numericCode));
    return r;
}

HttpResponse HttpResponse::EpicError(unsigned httpStatus,
                                       std::string_view errorCode,
                                       std::string_view message,
                                       int numericCode) {
    HttpResponse r;
    r.status_ = httpStatus;

    Embeddium::Json j;
    j["errorCode"]       = std::string(errorCode);
    j["errorMessage"]    = std::string(message);
    j["numericErrorCode"] = numericCode;
    j["originatingService"] = "any";
    j["intent"]          = "prod";

    r.body_ = j.dump();
    r.resp_.set(http::field::content_type, "application/json");
    r.resp_.set("X-Epic-Error-Name", errorCode);
    r.resp_.set("X-Epic-Error-Code", std::to_string(numericCode));
    return r;
}

// ── Build (move) ──────────────────────────────────────────────────────────────

HttpResponse::BeastResponse HttpResponse::Build() {
    resp_.result(status_);
    resp_.body() = std::move(body_);
    resp_.prepare_payload(); // sets Content-Length
    return std::move(resp_);
}

} // namespace Embeddium
