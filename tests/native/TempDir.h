// A fresh folder under the system temp folder, removed afterwards.
#pragma once

#include <chrono>
#include <filesystem>
#include <random>
#include <string>

class TempDir {
public:
    TempDir() {
        std::mt19937_64 random(static_cast<unsigned long long>(
            std::chrono::steady_clock::now().time_since_epoch().count()));
        path_ = std::filesystem::temp_directory_path() / ("ipt-test-" + std::to_string(random()));
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(path_, ec);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    std::string Path() const {
        const auto s = path_.u8string();
        return std::string(s.begin(), s.end());
    }
    std::string File(const std::string& name) const {
        const auto s = (path_ / name).u8string();
        return std::string(s.begin(), s.end());
    }

private:
    std::filesystem::path path_;
};
