#include "games/vivid_wave/player_settings.h"

#include "hook/game_module.h"

namespace dilemma::vivid_wave::player_settings {

namespace {

constexpr game::Global<std::uintptr_t> game_data{0x886950};
constexpr std::uintptr_t settings_in_game_data = 0x08;

}

std::uintptr_t address()
{
    const std::uintptr_t data = game_data.get();
    return data == 0 ? 0 : data + settings_in_game_data;
}

int get(const Field<std::int32_t>& field)
{
    const std::uintptr_t settings = address();
    return settings == 0 ? 0 : field.get(settings);
}

void set(const Field<std::int32_t>& field, int value)
{
    if (const std::uintptr_t settings = address(); settings != 0) {
        field.set(settings, value);
    }
}

}
