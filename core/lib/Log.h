// The log: one file a day, ipt-YYYY-MM-DD.log, kept for 7 days and capped at
// 5 MB each. Every line is "<time> <level> <module> <message>".
#pragma once

#include <ipt/Log.h>

#include <cstdint>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

const char* ToString(LogLevel level);
std::optional<LogLevel> ParseLogLevel(std::string_view text);

// The local time now, as "YYYY-MM-DD" and "YYYY-MM-DDTHH:MM:SS.mmm".
struct LogTime {
    std::string day;
    std::string stamp;
};
LogTime LocalLogTime();

std::string LogFileName(std::string_view day);
std::string FormatLogLine(std::string_view stamp, LogLevel level, std::string_view module, std::string_view message);
// Log files older than keepDays before today, among names in the folder.
std::vector<std::string> LogFilesToPrune(const std::vector<std::string>& names, std::string_view today, int keepDays);

class Log {
public:
    struct Options {
        std::string directory;
        int keepDays = 7;
        std::uintmax_t maxBytes = 5 * 1024 * 1024;
        std::function<LogTime()> clock = LocalLogTime;
    };

    explicit Log(Options options);

    void SetLevel(LogLevel level);
    LogLevel Level() const;
    void Write(LogLevel level, std::string_view module, std::string_view message);
    // Removes log files past the keep period. Called at startup.
    void Prune();
    std::string CurrentFile() const;

private:
    Options options_;
    LogLevel level_ = LogLevel::Info;
    mutable std::mutex mutex_;
    std::string day_;
    std::uintmax_t bytes_ = 0;
    bool capped_ = false;
};

} // namespace ipt
