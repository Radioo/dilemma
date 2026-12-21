#include "features/play_offsets.h"

#include "features/profile_offsets.h"
#include "hook/game_log.h"

#include <algorithm>
#include <format>

namespace dilemma::play_offsets {

namespace {

constexpr int limit_ms = 64;

struct Keys {
    std::size_t raise;
    std::size_t lower;
};

constexpr std::array<Keys, settings> keys_of{Keys{8, 2}, Keys{9, 3}};

std::array<int, settings> g_values{};
Keypad g_held{};
bool g_in_matching = false;

void step(std::size_t setting, int delta)
{
    const int value = std::clamp(g_values[setting] + delta, -limit_ms, limit_ms);
    if (value == g_values[setting]) {
        return;
    }
    g_values[setting] = value;
    game_log::write(std::format("offsets: audio {} ms, video {} ms", g_values[audio], g_values[video]));
}

}

void follow(const Moment& moment)
{
    if (moment.matching && !g_in_matching && moment.first_track) {
        set(profile_offsets::take_loaded().value_or(Values{}));
    }
    g_in_matching = moment.matching;
    profile_offsets::remember(g_values);
    if (moment.held) {
        read_keypad(*moment.held, moment.matching, moment.audio_editable);
    }
}

void set(const Values& values)
{
    for (std::size_t setting = 0; setting < settings; ++setting) {
        g_values[setting] = std::clamp(values[setting], -limit_ms, limit_ms);
    }
    game_log::write(std::format("offsets: loaded audio {} ms, video {} ms", g_values[audio], g_values[video]));
}

void read_keypad(const Keypad& held, bool editing, bool audio_editable)
{
    const auto pressed = [&](std::size_t key) { return held[key] != 0 && g_held[key] == 0; };
    for (std::size_t setting = 0; editing && setting < settings; ++setting) {
        if (setting == audio && !audio_editable) {
            continue;
        }
        if (pressed(keys_of[setting].raise)) {
            step(setting, 1);
        }
        if (pressed(keys_of[setting].lower)) {
            step(setting, -1);
        }
    }
    g_held = held;
}

int value(std::size_t setting)
{
    return g_values[setting];
}

bool any_set()
{
    return std::ranges::any_of(g_values, [](int value) { return value != 0; });
}

}
