#pragma once
// A fresh directory under the system's temporary directory, unique per call,
// so that two galsim_tests running at once never share (or delete) each
// other's files. Remove it with std::filesystem::remove_all when done.

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace galsim::test {

inline std::filesystem::path unique_temp_dir(std::string_view stem) {
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    const auto now = static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    for (std::uint64_t n = 0;; ++n) {
        const std::filesystem::path dir = base / (std::string(stem) + "_" + std::to_string(now) + "_" + std::to_string(n));
        std::error_code error;
        if (std::filesystem::create_directory(dir, error)) return dir;  // false: it exists (or failed): next name
        if (n > 1000) return dir;  // give up; the caller's create_directories reports it
    }
}

}  // namespace galsim::test
