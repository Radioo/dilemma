#include "core/clip_follow.h"

#include "core/units.h"

#include <bit>
#include <cstddef>

namespace dilemma::clip_follow {

namespace {

constexpr double nearest_pixel = 0.5;
constexpr double whole_percent = 100.0;

float whole(double value)
{
    return static_cast<float>(static_cast<int>(value));
}

float multiplied_along(float shown, float frame, float halfway, bool restyled_after)
{
    if (shown == frame && (frame != 0.0F || !restyled_after)) {
        return halfway;
    }
    return frame != 0.0F ? shown * halfway / frame : shown;
}

template <std::size_t Count>
void add_motion(
    std::array<float, Count>& shown, const std::array<float, Count>& frame, const std::array<float, Count>& halfway)
{
    for (std::size_t i = 0; i < Count; ++i) {
        shown[i] += halfway[i] - frame[i];
    }
}

template <std::size_t Count>
void take_back_half(
    std::array<float, Count>& shown, const std::array<float, Count>& placed, const std::array<float, Count>& frame_end)
{
    for (std::size_t i = 0; i < Count; ++i) {
        shown[i] -= (frame_end[i] - placed[i]) * units::half;
    }
}

std::int32_t half_a_step(std::uint32_t frame, std::uint32_t frame_end)
{
    return (static_cast<std::int32_t>(frame_end) - static_cast<std::int32_t>(frame)) / 2;
}

float half_a_real_step(std::uint32_t frame, std::uint32_t frame_end)
{
    return (std::bit_cast<float>(frame_end) - std::bit_cast<float>(frame)) * static_cast<float>(units::half);
}

}

Placement placed_on(const Placement& clip, const std::array<int, 2>& offset)
{
    Placement placed = clip;
    for (std::size_t axis = 0; axis < offset.size(); ++axis) {
        placed.position[axis] = whole(clip.position[axis] + nearest_pixel) + static_cast<float>(offset[axis]);
        placed.anchor[axis] = whole(clip.anchor[axis]);
    }
    return placed;
}

Placement without_shape(const Placement& placed)
{
    return {.position = placed.position, .scale{1.0F, 1.0F}, .color{1.0F, 1.0F, 1.0F, placed.color[3]}};
}

int faded_percent(float clip_opacity, int percent)
{
    const int clip_percent = static_cast<int>(clip_opacity * whole_percent);
    return static_cast<int>(percent * static_cast<double>(static_cast<float>(clip_percent / whole_percent)));
}

Placement trailing(const Placement& halfway, const Placement& placed, const Placement& frame_end)
{
    Placement shown = halfway;
    take_back_half(shown.position, placed.position, frame_end.position);
    take_back_half(shown.anchor, placed.anchor, frame_end.anchor);
    take_back_half(shown.scale, placed.scale, frame_end.scale);
    take_back_half(shown.color, placed.color, frame_end.color);
    for (std::size_t axis = 0; axis < shown.position.size(); ++axis) {
        shown.position[axis] = whole(shown.position[axis]);
        shown.anchor[axis] = whole(shown.anchor[axis]);
    }
    return shown;
}

Placement moved_along(const Placement& shown, const Followed& followed)
{
    const Placement& frame = followed.frame;
    const Placement& halfway = followed.halfway;
    Placement moved = shown;
    add_motion(moved.position, frame.position, halfway.position);
    add_motion(moved.anchor, frame.anchor, halfway.anchor);
    for (std::size_t axis = 0; axis < moved.scale.size(); ++axis) {
        moved.scale[axis]
            = multiplied_along(shown.scale[axis], frame.scale[axis], halfway.scale[axis], followed.restyled_after);
    }
    for (std::size_t channel = 0; channel < moved.color.size(); ++channel) {
        moved.color[channel] = multiplied_along(
            shown.color[channel], frame.color[channel], halfway.color[channel], followed.restyled_after);
    }
    return moved;
}

void trail_words(std::span<std::uint32_t> halfway, const TrailedWords& words)
{
    for (std::size_t i = 0; i < halfway.size(); ++i) {
        const std::uint32_t frame = words.frame[i];
        const std::uint32_t frame_end = words.frame_end[i];
        if (frame == frame_end) {
            continue;
        }
        const float real = std::bit_cast<float>(halfway[i]) - half_a_real_step(frame, frame_end);
        switch (words.kinds[i]) {
        case WordKind::not_placed:
        case WordKind::kept:
            break;
        case WordKind::whole:
            halfway[i] -= static_cast<std::uint32_t>(half_a_step(frame, frame_end));
            break;
        case WordKind::real:
            halfway[i] = std::bit_cast<std::uint32_t>(real);
            break;
        case WordKind::whole_real:
            halfway[i] = std::bit_cast<std::uint32_t>(whole(real));
            break;
        }
    }
}

void keep_later_changes(std::span<std::uint32_t> halfway, const PlacedWords& words)
{
    for (std::size_t i = 0; i < halfway.size(); ++i) {
        if (words.shown[i] != words.frame[i]) {
            halfway[i] = words.shown[i];
        }
    }
}

}
