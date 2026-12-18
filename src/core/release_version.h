#pragma once

#include <compare>
#include <optional>
#include <string_view>

namespace dilemma {

struct ReleaseVersion {
    int major = 0;
    int minor = 0;
    int patch = 0;

    auto operator<=>(const ReleaseVersion&) const = default;
};

[[nodiscard]] std::optional<ReleaseVersion> parse_release_version(std::string_view text);

}
