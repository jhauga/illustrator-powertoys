// A module's health as the settings window shows it: ok, warning or error,
// with a message. Problems found in notifiers and timers go here and to the
// log, never to a modal alert.
#pragma once

#include <string>
#include <utility>

namespace ipt {

enum class StatusLevel { Ok, Warning, Error };

class ModuleStatus {
public:
    virtual ~ModuleStatus() = default;
    virtual void Set(StatusLevel level, std::string message) = 0;

    void Ok(std::string message = {}) { Set(StatusLevel::Ok, std::move(message)); }
    void Warning(std::string message) { Set(StatusLevel::Warning, std::move(message)); }
    void Error(std::string message) { Set(StatusLevel::Error, std::move(message)); }
};

} // namespace ipt
