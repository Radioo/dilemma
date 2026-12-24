#include "games/gravity_wars/player_params.h"

#include "core/memory.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <cstdint>
#include <utility>

namespace dilemma::gravity_wars::player_params {

namespace {

constexpr CodeSite get_param{0x15A120, {0x83, 0xEC, 0x0C, 0x53, 0x56}};
constexpr CodeSite set_param{0x15A080, {0x51, 0x53, 0x8B, 0x5C, 0x24}};
constexpr game::Global<std::uintptr_t> player_items{0x8144308};

constexpr CodeSite send_settings{0x1C8670, {0x8B, 0x06, 0x53, 0x8B, 0x1D}};
constexpr game::Global<std::uintptr_t> player_profile{0x81CD488};
constexpr std::uintptr_t settings_in_profile = 0x04;

namespace settings {
constexpr Field<std::int32_t> lane_speed{0x00};
constexpr Field<std::int32_t> lane_speed_lock{0x04};
constexpr Field<std::int32_t> judgement_place{0x14};
}

bool player_items_exist()
{
    return player_items.get() != 0;
}

const Field<std::int32_t>& field_of(Param param)
{
    switch (param) {
    case Param::lane_speed_lock:
        return settings::lane_speed_lock;
    case Param::judgement_place:
        return settings::judgement_place;
    case Param::lane_speed:
        break;
    }
    return settings::lane_speed;
}

}

std::uintptr_t settings_in_heavenly_haven()
{
    const std::uintptr_t profile = player_profile.get();
    return profile == 0 ? 0 : profile + settings_in_profile;
}

bool matches_build()
{
    if (running_edition() == Edition::heavenly_haven) {
        return game::matches(send_settings);
    }
    return game::matches(get_param) && game::matches(set_param);
}

int get(Param param)
{
    if (running_edition() == Edition::heavenly_haven) {
        const std::uintptr_t player = settings_in_heavenly_haven();
        return player == 0 ? 0 : field_of(param).get(player);
    }
    if (!player_items_exist()) {
        return 0;
    }
    return register_calls::eax_of_recorded_call(
        get_param.address(game::base()), {.eax = static_cast<std::uintptr_t>(std::to_underlying(param)), .first = 0});
}

void set(Param param, int value)
{
    if (running_edition() == Edition::heavenly_haven) {
        if (const std::uintptr_t player = settings_in_heavenly_haven(); player != 0) {
            field_of(param).set(player, value);
        }
        return;
    }
    if (!player_items_exist()) {
        return;
    }
    register_calls::eax_of_recorded_call(set_param.address(game::base()),
        {.eax = static_cast<std::uintptr_t>(std::to_underlying(param)), .first = static_cast<std::uintptr_t>(value)});
}

}
