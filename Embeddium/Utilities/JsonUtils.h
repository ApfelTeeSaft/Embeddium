#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// JsonUtils.h
//   Convenience header that pulls in nlohmann/json and provides type aliases
//   and small helpers used throughout the codebase.
// ─────────────────────────────────────────────────────────────────────────────

// Suppress noisy warnings from the nlohmann header on MSVC
#pragma warning(push)
#pragma warning(disable: 4127 4244 4996)
#include "../vendor/nlohmann/json.hpp"
#pragma warning(pop)

namespace Embeddium {

using Json = nlohmann::json;

namespace JsonUtils {

// Parse JSON string; returns empty object on failure (never throws)
inline Json ParseSafe(std::string_view text) {
    try {
        return Json::parse(text);
    } catch (...) {
        return Json::object();
    }
}

// Deep-copy a JSON value (equivalent to JSON.parse(JSON.stringify(obj)) in JS)
inline Json DeepCopy(const Json& j) {
    return Json::parse(j.dump());
}

// Get string value with default
inline std::string GetStr(const Json& j, std::string_view key,
                           std::string_view def = "") {
    if (j.is_object() && j.contains(key)) {
        const auto& v = j.at(std::string(key));
        if (v.is_string()) return v.get<std::string>();
    }
    return std::string(def);
}

// Get int value with default
inline int GetInt(const Json& j, std::string_view key, int def = 0) {
    if (j.is_object() && j.contains(key)) {
        const auto& v = j.at(std::string(key));
        if (v.is_number_integer()) return v.get<int>();
        if (v.is_number()) return static_cast<int>(v.get<double>());
    }
    return def;
}

// Get bool value with default
inline bool GetBool(const Json& j, std::string_view key, bool def = false) {
    if (j.is_object() && j.contains(key)) {
        const auto& v = j.at(std::string(key));
        if (v.is_boolean()) return v.get<bool>();
        if (v.is_string()) {
            std::string s = v.get<std::string>();
            return s == "true" || s == "1";
        }
    }
    return def;
}

// Get double value with default
inline double GetDouble(const Json& j, std::string_view key, double def = 0.0) {
    if (j.is_object() && j.contains(key)) {
        const auto& v = j.at(std::string(key));
        if (v.is_number()) return v.get<double>();
    }
    return def;
}

} // namespace JsonUtils
} // namespace Embeddium
