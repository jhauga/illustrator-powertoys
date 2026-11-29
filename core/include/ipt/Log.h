// A logger bound to one module. Every line it writes carries the module id.
#pragma once

#include <string_view>

namespace ipt {

enum class LogLevel { Error = 0, Warn = 1, Info = 2, Debug = 3 };

class ModuleLog {
public:
    virtual ~ModuleLog() = default;
    virtual void Write(LogLevel level, std::string_view message) = 0;

    void Error(std::string_view message) { Write(LogLevel::Error, message); }
    void Warn(std::string_view message) { Write(LogLevel::Warn, message); }
    void Info(std::string_view message) { Write(LogLevel::Info, message); }
    void Debug(std::string_view message) { Write(LogLevel::Debug, message); }
};

} // namespace ipt
