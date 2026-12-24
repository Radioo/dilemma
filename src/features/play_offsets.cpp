#include "features/play_offsets.h"

#include "features/profile_settings.h"
#include "hook/game_log.h"

#include <algorithm>
#include <format>

namespace dilemma::play_offsets {

namespace {

struct Keys {
    std::size_t raise;
    std::size_t lower;
};

constexpr std::array<Keys, settings> keys_of{Keys{8, 2}, Keys{9, 3}};

std::array<int, settings> g_values{};
Keypad g_held{};
bool g_in_matching = false;

}

void follow(const Moment& moment)
{
    if (moment.matching && !g_in_matching && moment.first_track) {
        profile_settings::load_once_per_credit();
    }
    g_in_matching = moment.matching;
    profile_settings::remember();
    if (moment.held) {
        read_keypad(*moment.held, moment.matching, moment.audio_editable);
    }
}

void set(std::size_t setting, int value)
{
    const int allowed = std::clamp(value, -limit_ms, limit_ms);
    if (allowed == g_values[setting]) {
        return;
    }
    g_values[setting] = allowed;
    game_log::write(std::format("offsets: audio {} ms, video {} ms", g_values[audio], g_values[video]));
}

void read_keypad(const Keypad& held, bool editing, bool audio_editable)
{
    const auto pressed = [&](std::size_t key) { return held[key] != 0 && g_held[key] == 0; };
    for (std::size_t setting = 0; editing && setting < settings; ++setting) {
        if (setting == audio && !audio_editable) {
            continue;
        }
        if (pressed(keys_of[setting].raise)) {
            set(setting, g_values[setting] + 1);
        }
        if (pressed(keys_of[setting].lower)) {
            set(setting, g_values[setting] - 1);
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
