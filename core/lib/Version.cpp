#include "lib/Version.h"

#include <charconv>
#include <regex>

namespace ipt {
namespace {

const char* const kStages[] = { "alpha", "beta", "rc" };

int StageIndex(std::string_view stage) {
    for (int i = 0; i < 3; ++i) {
        if (stage == kStages[i]) return i;
    }
    return -1;
}

bool ToInt(const std::string& text, int& out) {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), out);
    return result.ec == std::errc() && result.ptr == text.data() + text.size();
}

void SetError(std::string* error, std::string message) {
    if (error) *error = std::move(message);
}

} // namespace

std::optional<Version> Version::Parse(std::string_view text) {
    static const std::regex pattern(
        R"(^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(-(alpha|beta|rc)\.(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*))?$)");
    const std::string s(text);
    std::smatch m;
    if (!std::regex_match(s, m, pattern)) return std::nullopt;
    Version v;
    if (!ToInt(m[1], v.major) || !ToInt(m[2], v.minor) || !ToInt(m[3], v.patch)) return std::nullopt;
    if (m[4].matched) {
        v.stage = m[5];
        if (!ToInt(m[6], v.a) || !ToInt(m[7], v.b) || !ToInt(m[8], v.c)) return std::nullopt;
    }
    return v;
}

std::string Version::Target() const {
    return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
}

std::string Version::ToString() const {
    if (stage.empty()) return Target();
    return Target() + "-" + stage + "." + std::to_string(a) + "." + std::to_string(b) + "." + std::to_string(c);
}

std::string Version::Numeric4() const { return Target() + ".0"; }

int Compare(const Version& l, const Version& r) {
    if (l.major != r.major) return l.major < r.major ? -1 : 1;
    if (l.minor != r.minor) return l.minor < r.minor ? -1 : 1;
    if (l.patch != r.patch) return l.patch < r.patch ? -1 : 1;
    if (l.stage.empty() || r.stage.empty()) {
        if (l.stage.empty() && r.stage.empty()) return 0;
        return l.stage.empty() ? 1 : -1; // a release follows its pre-releases
    }
    // Identifiers left to right: the stage compares in ASCII order, which
    // puts alpha < beta < rc, then the numbers numerically.
    if (l.stage != r.stage) return l.stage < r.stage ? -1 : 1;
    if (l.a != r.a) return l.a < r.a ? -1 : 1;
    if (l.b != r.b) return l.b < r.b ? -1 : 1;
    if (l.c != r.c) return l.c < r.c ? -1 : 1;
    return 0;
}

std::optional<Version> ApplyBump(const Version& current, Bump bump, std::string* error) {
    Version next = current;
    switch (bump) {
    case Bump::C:
        if (current.IsPrerelease()) ++next.c;
        else ++next.patch;
        break;
    case Bump::B:
        if (current.IsPrerelease()) { ++next.b; next.c = 0; }
        else { ++next.minor; next.patch = 0; }
        break;
    case Bump::A:
        if (current.IsPrerelease()) { ++next.a; next.b = 0; next.c = 0; }
        else { ++next.major; next.minor = 0; next.patch = 0; }
        break;
    case Bump::Release:
        if (current.stage != "rc") {
            SetError(error, current.ToString() + " is not a release candidate");
            return std::nullopt;
        }
        next.stage.clear();
        next.a = next.b = next.c = 0;
        break;
    }
    return next;
}

std::optional<Version> ApplyStage(const Version& current, std::string_view stage, std::string* error) {
    const int to = StageIndex(stage);
    if (to <= 0) {
        SetError(error, "a stage bump takes beta or rc");
        return std::nullopt;
    }
    if (!current.IsPrerelease()) {
        SetError(error, current.ToString() + " is a release; start the next target instead");
        return std::nullopt;
    }
    if (to <= StageIndex(current.stage)) {
        SetError(error, "a stage only moves forward");
        return std::nullopt;
    }
    Version next = current;
    next.stage = std::string(stage);
    next.a = next.b = next.c = 0;
    return next;
}

std::optional<Version> ApplyTarget(const Version& current, std::string_view target, std::string* error) {
    const auto parsed = Version::Parse(target);
    if (!parsed || parsed->IsPrerelease()) {
        SetError(error, "a target is a plain x.y.z version");
        return std::nullopt;
    }
    Version currentTarget = current;
    currentTarget.stage.clear();
    currentTarget.a = currentTarget.b = currentTarget.c = 0;
    if (Compare(*parsed, currentTarget) <= 0) {
        SetError(error, "the new target must be greater than " + currentTarget.ToString());
        return std::nullopt;
    }
    Version next = *parsed;
    next.stage = "alpha";
    return next;
}

std::optional<HostVersion> HostVersion::Parse(std::string_view text) {
    static const std::regex pattern(R"(^(\d{1,4})(?:\.(\d{1,4}))?(?:\.(\d{1,6}))?(?:\.\d+)*$)");
    const std::string s(text);
    std::smatch m;
    if (!std::regex_match(s, m, pattern)) return std::nullopt;
    HostVersion v;
    ToInt(m[1], v.major);
    if (m[2].matched) ToInt(m[2], v.minor);
    if (m[3].matched) ToInt(m[3], v.revision);
    return v;
}

std::string HostVersion::ToString() const {
    return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(revision);
}

bool HostMatches(std::string_view pattern, const HostVersion& host) {
    static const std::regex form(R"(^(\d+)(?:\.(\d+|x))?(?:\.(\d+|x))?$)");
    const std::string s(pattern);
    std::smatch m;
    if (!std::regex_match(s, m, form)) return false;
    int value = 0;
    if (!ToInt(m[1], value) || value != host.major) return false;
    const auto part = [&](int index, int actual) {
        if (!m[index].matched || m[index] == "x") return true;
        int expected = 0;
        return ToInt(m[index], expected) && expected == actual;
    };
    // "30" alone means the whole major version, like "30.x".
    if (m[2].matched && m[2] == "x" && m[3].matched) return false; // "30.x.2" is not a pattern
    return part(2, host.minor) && part(3, host.revision);
}

bool HostIsTested(const std::vector<std::string>& patterns, const HostVersion& host) {
    for (const auto& p : patterns) {
        if (HostMatches(p, host)) return true;
    }
    return false;
}

} // namespace ipt
