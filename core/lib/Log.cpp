#include "lib/Log.h"

#include "lib/Files.h"

#include <charconv>
#include <chrono>
#include <cstdio>
#include <ctime>

namespace ipt {
namespace {

// Days since 1970-01-01 for a "YYYY-MM-DD" day, for comparing days.
std::optional<long> DayNumber(std::string_view day) {
    int y = 0, m = 0, d = 0;
    if (day.size() != 10 || day[4] != '-' || day[7] != '-') return std::nullopt;
    const auto field = [&](size_t at, size_t length, int& out) {
        const auto r = std::from_chars(day.data() + at, day.data() + at + length, out);
        return r.ec == std::errc() && r.ptr == day.data() + at + length;
    };
    if (!field(0, 4, y) || !field(5, 2, m) || !field(8, 2, d)) return std::nullopt;
    if (m < 1 || m > 12 || d < 1 || d > 31) return std::nullopt;
    // Howard Hinnant's days_from_civil.
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

} // namespace

const char* ToString(LogLevel level) {
    switch (level) {
    case LogLevel::Error: return "error";
    case LogLevel::Warn: return "warn";
    case LogLevel::Info: return "info";
    case LogLevel::Debug: return "debug";
    }
    return "info";
}

std::optional<LogLevel> ParseLogLevel(std::string_view text) {
    if (text == "error") return LogLevel::Error;
    if (text == "warn") return LogLevel::Warn;
    if (text == "info") return LogLevel::Info;
    if (text == "debug") return LogLevel::Debug;
    return std::nullopt;
}

LogTime LocalLogTime() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const std::time_t t = system_clock::to_time_t(now);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char day[16];
    char base[32];
    std::strftime(day, sizeof day, "%Y-%m-%d", &local);
    std::strftime(base, sizeof base, "%Y-%m-%dT%H:%M:%S", &local);
    const int ms = static_cast<int>(duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000);
    char stamp[40];
    std::snprintf(stamp, sizeof stamp, "%s.%03d", base, ms);
    return { day, stamp };
}

std::string LogFileName(std::string_view day) { return "ipt-" + std::string(day) + ".log"; }

std::string FormatLogLine(std::string_view stamp, LogLevel level, std::string_view module, std::string_view message) {
    std::string line;
    line.reserve(stamp.size() + module.size() + message.size() + 16);
    line += stamp;
    line += ' ';
    line += ToString(level);
    line += ' ';
    line += module.empty() ? std::string_view("core") : module;
    line += ' ';
    // One entry per line: line breaks in a message become spaces.
    for (char c : message) line += (c == '\n' || c == '\r') ? ' ' : c;
    line += '\n';
    return line;
}

std::vector<std::string> LogFilesToPrune(const std::vector<std::string>& names, std::string_view today, int keepDays) {
    std::vector<std::string> out;
    const auto todayNumber = DayNumber(today);
    if (!todayNumber) return out;
    for (const auto& name : names) {
        if (name.size() != 18 || name.rfind("ipt-", 0) != 0 || name.substr(14) != ".log") continue;
        const auto number = DayNumber(std::string_view(name).substr(4, 10));
        if (number && *todayNumber - *number >= keepDays) out.push_back(name);
    }
    return out;
}

Log::Log(Options options) : options_(std::move(options)) {}

void Log::SetLevel(LogLevel level) {
    std::lock_guard lock(mutex_);
    level_ = level;
}

LogLevel Log::Level() const {
    std::lock_guard lock(mutex_);
    return level_;
}

void Log::Write(LogLevel level, std::string_view module, std::string_view message) {
    std::lock_guard lock(mutex_);
    if (static_cast<int>(level) > static_cast<int>(level_) || options_.directory.empty()) return;
    const LogTime now = options_.clock();
    const std::string file = files::Join(options_.directory, LogFileName(now.day));
    if (now.day != day_) {
        day_ = now.day;
        bytes_ = files::Size(file).value_or(0);
        capped_ = bytes_ >= options_.maxBytes;
    }
    if (capped_) return;
    std::string line = FormatLogLine(now.stamp, level, module, message);
    if (bytes_ + line.size() > options_.maxBytes) {
        line = FormatLogLine(now.stamp, LogLevel::Warn, "core", "log size limit reached; nothing more is logged today");
        capped_ = true;
    }
    if (files::Append(file, line)) bytes_ += line.size();
}

void Log::Prune() {
    std::lock_guard lock(mutex_);
    if (options_.directory.empty()) return;
    const LogTime now = options_.clock();
    for (const auto& name : LogFilesToPrune(files::List(options_.directory), now.day, options_.keepDays)) {
        files::Remove(files::Join(options_.directory, name));
    }
}

std::string Log::CurrentFile() const {
    std::lock_guard lock(mutex_);
    return files::Join(options_.directory, LogFileName(options_.clock().day));
}

} // namespace ipt
