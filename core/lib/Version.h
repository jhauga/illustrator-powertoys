// Release versions (<target>-<stage>.<A>.<B>.<C>, the rules of
// tools/version.mjs) and Illustrator host versions with tested-host patterns.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ipt {

struct Version {
    int major = 0, minor = 0, patch = 0;
    std::string stage; // empty for a release, else alpha, beta or rc
    int a = 0, b = 0, c = 0;

    static std::optional<Version> Parse(std::string_view text);
    std::string ToString() const;
    std::string Target() const;   // "1.0.0", for fields that take numbers only
    std::string Numeric4() const; // "1.0.0.0"
    bool IsPrerelease() const { return !stage.empty(); }
};

// Semver precedence: negative, zero or positive.
int Compare(const Version& left, const Version& right);

enum class Bump { C, B, A, Release };
std::optional<Version> ApplyBump(const Version& current, Bump bump, std::string* error = nullptr);
std::optional<Version> ApplyStage(const Version& current, std::string_view stage, std::string* error = nullptr);
std::optional<Version> ApplyTarget(const Version& current, std::string_view target, std::string* error = nullptr);

struct HostVersion {
    int major = 0, minor = 0, revision = 0;
    static std::optional<HostVersion> Parse(std::string_view text); // "30.8.2", "31.0"
    std::string ToString() const;
};

// "30.x" matches any 30; "30.8.x" any 30.8; "30.8.2" only that.
bool HostMatches(std::string_view pattern, const HostVersion& host);
bool HostIsTested(const std::vector<std::string>& patterns, const HostVersion& host);

} // namespace ipt
