#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <flat_map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen {

[[nodiscard]] std::string escaped_ifs_name(std::string_view name);
[[nodiscard]] std::string md5_text(std::string_view text);
[[nodiscard]] std::uint32_t ifs_build_time(const std::filesystem::path& file);

class IfsPackage {
public:
    explicit IfsPackage(std::vector<std::uint8_t> bytes);
    [[nodiscard]] static IfsPackage load(const std::filesystem::path& file);

    [[nodiscard]] std::optional<std::span<const std::uint8_t>> find(
        std::string_view directory, std::string_view name) const;

private:
    struct Extent {
        std::size_t at = 0;
        std::size_t size = 0;
    };

    std::vector<std::uint8_t> m_bytes;
    std::flat_map<std::string, Extent, std::less<>> m_files;
};

}
