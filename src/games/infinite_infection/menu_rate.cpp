#include "games/infinite_infection/menu_rate.h"
#include "core/units.h"
#include "features/frame_branch.h"

#include "features/network_pump.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::infinite_infection::menu_rate {

namespace {

constexpr auto tick_steps = static_cast<std::uint32_t>(frame_branch::updates_per_frame);

constexpr network_pump::Layout network_pump{
    .pump_call{0x1BD5, {0xE8, 0x46, 0x16, 0x0E, 0x00}},
    .retry_wait{{0xE4646, {0x2C, 0x01, 0x00, 0x00, 0xA3}}, {0x59, 0x02, 0x00, 0x00, 0xA3}},
    .enabled{0x5BD3FCE},
    .connection_state{0x3398EE8},
    .request_queue{0x5BD3FF0},
    .connection_step{0xE4620},
    .request_queue_step{0xE3580},
};

constexpr double sound_fade_step_per_update = 0.01111000031232834 / 2.0;
constexpr game::ConstantOperand sound_fade_step{{0xD486F, {0x05, 0xC0, 0x7F, 0x15, 0x10}}, &sound_fade_step_per_update};
constexpr CodeSite tower_led_step_compare{0xE1869, {0x38, 0x56, 0x11, 0x7E, 0x2F}};

constexpr std::array button_repeat_polls{
    game::CodePatch{{0xDEB86, {0x83, 0xF8, 0x12, 0x72, 0x12}}, {0x83, 0xF8, 0x24, 0x72, 0x12}},
    game::CodePatch{{0xDEB8B, {0x83, 0xC0, 0xEE, 0x33, 0xD2}}, {0x83, 0xC0, 0xDC, 0x33, 0xD2}},
    game::CodePatch{{0xDEB90, {0xB9, 0x0C, 0x00, 0x00, 0x00}}, {0xB9, 0x18, 0x00, 0x00, 0x00}},
};

safetyhook::MidHook g_tower_led_step_hook;

void on_tower_led_step_compare(safetyhook::Context& ctx)
{
    const std::uint32_t frames = ctx.edx & units::low_byte_mask;
    ctx.edx = (ctx.edx & ~units::low_byte_mask) | ((frames * tick_steps + 1U) & units::low_byte_mask);
}

bool all_sites_match()
{
    for (const game::CodePatch& patch : button_repeat_polls) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    return game::matches(sound_fade_step.site) && game::matches(tower_led_step_compare);
}

}

bool install()
{
    if (!all_sites_match()) {
        return false;
    }
    game::patch_all(button_repeat_polls);
    game::patch_constant_operand(sound_fade_step);
    g_tower_led_step_hook = game::mid_hook_at(tower_led_step_compare, on_tower_led_step_compare);
    return network_pump::install(network_pump, frame_loop::updates) && g_tower_led_step_hook;
}

}
