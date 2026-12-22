#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace dilemma::clip_follow {

struct Placement {
    std::array<float, 2> position{};
    std::array<float, 2> anchor{};
    std::array<float, 2> scale{};
    std::array<float, 4> color{};

    friend bool operator==(const Placement&, const Placement&) = default;
};

struct Followed {
    Placement frame;
    Placement halfway;
    bool restyled_after = false;
};

[[nodiscard]] Placement placed_on(const Placement& clip, const std::array<int, 2>& offset);
[[nodiscard]] Placement without_shape(const Placement& placed);
[[nodiscard]] int faded_percent(float clip_opacity, int percent);
[[nodiscard]] Placement trailing(const Placement& halfway, const Placement& placed, const Placement& frame_end);
[[nodiscard]] Placement moved_along(const Placement& shown, const Followed& followed);

struct PlacedWords {
    std::span<const std::uint32_t> frame;
    std::span<const std::uint32_t> shown;
};

enum class WordKind : std::uint8_t {
    not_placed,
    kept,
    whole,
    real,
    whole_real,
};

struct TrailedWords {
    std::span<const std::uint32_t> frame;
    std::span<const std::uint32_t> frame_end;
    std::span<const WordKind> kinds;
};

void trail_words(std::span<std::uint32_t> halfway, const TrailedWords& words);
void keep_later_changes(std::span<std::uint32_t> halfway, const PlacedWords& words);

}
