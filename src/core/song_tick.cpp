#include "core/song_tick.h"

#include <algorithm>

namespace dilemma::song_tick {

namespace {

constexpr std::int32_t first_second = 60;
constexpr std::uint32_t frames_per_second = 60;
constexpr std::uint32_t target_rounding = 3500;
constexpr std::uint32_t ms_per_second = 1000;

}

Progress next_frame(const Rules& rules, Progress progress, std::int32_t target)
{
    if (target <= 0) {
        const std::int32_t waiting = rules.starts_at_zero && target == 0 ? 0 : progress.tick;
        return {.tick = waiting, .behind = progress.behind};
    }
    const std::int32_t next = progress.tick + 1;
    if (next >= target) {
        return {.tick = next >= target + rules.hold_ahead ? progress.tick : next, .behind = 0};
    }
    const std::int32_t behind = progress.behind + 1;
    const bool catches_up = behind >= rules.behind_frames || next <= target - rules.far_behind;
    return {.tick = catches_up ? next + 1 : next, .behind = behind};
}

Progress next_update(const Rules& rules, Progress doubled, std::int32_t doubled_target, bool frame_start)
{
    if (!frame_start) {
        return {.tick = doubled.tick < 0 ? doubled.tick : doubled.tick | 1, .behind = doubled.behind};
    }
    const std::int32_t tick = std::max(doubled.tick, -1) >> 1;
    const Progress next = next_frame(rules, {.tick = tick, .behind = doubled.behind}, doubled_target / 2);
    const std::int32_t shown = next.tick < 0 ? -1 : next.tick * 2;
    return {.tick = std::max({doubled.tick, -1, shown}), .behind = next.behind};
}

std::int32_t next_target(std::int32_t doubled_target, std::uint32_t sound_ms)
{
    if (doubled_target < 0) {
        return doubled_target;
    }
    const std::int32_t target = doubled_target / 2;
    const auto sound = static_cast<std::int32_t>((sound_ms * frames_per_second + target_rounding) / ms_per_second);
    const bool music_ended = target > first_second && sound <= first_second;
    return 2 * (music_ended ? target + 1 : std::max(sound, 0));
}

}
