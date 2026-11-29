// A module's current, validated settings, and its slice of state.json.
#pragma once

#include <ipt/Json.h>

#include <string>
#include <string_view>
#include <utility>

namespace ipt {

// Values always match the module's schema in module.json, so a getter falls
// back only when a key is missing.
class Settings {
public:
    Settings() : values_(Json::object()) {}
    explicit Settings(Json values) : values_(std::move(values)) {}

    // Supported T: bool, int, double, std::string, std::vector<std::string>,
    // Json. A missing key or another type gives fallback.
    template <typename T>
    T Get(std::string_view key, T fallback = T{}) const {
        const auto it = values_.find(key);
        if (it == values_.end()) return fallback;
        try {
            return it->template get<T>();
        } catch (const Json::exception&) {
            return fallback;
        }
    }

    bool Has(std::string_view key) const { return values_.contains(key); }
    const Json& Values() const { return values_; }

private:
    Json values_;
};

// Small data that is not a setting, such as recent commands or the time of
// the last snapshot. Saved to state.json shortly after each change.
class StateSlice {
public:
    virtual ~StateSlice() = default;
    virtual Json Read(std::string_view key) const = 0;
    virtual void Write(std::string_view key, Json value) = 0;
    virtual void Erase(std::string_view key) = 0;

    template <typename T>
    T Get(std::string_view key, T fallback = T{}) const {
        const Json value = Read(key);
        if (value.is_null()) return fallback;
        try {
            return value.template get<T>();
        } catch (const Json::exception&) {
            return fallback;
        }
    }

    template <typename T>
    void Set(std::string_view key, T&& value) {
        Write(key, Json(std::forward<T>(value)));
    }
};

} // namespace ipt
