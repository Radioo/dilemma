#include "games/gravity_wars/clip_placing_steps.h"

#include "core/clip_follow.h"
#include "core/memory.h"
#include "games/gravity_wars/field_pose.h"
#include "games/gravity_wars/menu_motion.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <optional>
#include <span>
#include <vector>

namespace dilemma::gravity_wars::clip_placing_steps {

namespace {

using register_calls::RecordedCall;
constexpr std::size_t placed_words = 0x19;
using PlacedWords = std::array<std::uint32_t, placed_words>;

struct Step {
    std::uintptr_t object = 0;
    std::uintptr_t function = 0;
    RecordedCall call;
    Field<PlacedWords> placed{0};
    std::optional<PlacedWords> frame;
    PlacedWords shown{};
    bool placed_by_motion = false;
};

constexpr CodeSite place_font{0x1AAB30, {0x83, 0xEC, 0x18, 0x53, 0x55}};
constexpr CodeSite place_text{0x1AB050, {0x83, 0xEC, 0x1C, 0x55, 0x8B}};
constexpr CodeSite place_text_box{0x1AC30, {0x83, 0xEC, 0x24, 0x80, 0x3F}};
constexpr CodeSite place_bonus_list{0x12CDC0, {0x83, 0xEC, 0x20, 0x53, 0x8B}};
constexpr CodeSite font_is_placed{0x1AAC47, {0x5D, 0x5B, 0x83, 0xC4, 0x18}};
constexpr CodeSite text_is_placed{0x1AB213, {0x5F, 0x5E, 0x5D, 0x83, 0xC4}};
constexpr CodeSite narrow_text_is_placed{0x1AB205, {0x5D, 0x83, 0xC4, 0x1C, 0xC2}};
constexpr CodeSite text_box_is_placed{0x1AD64, {0x5E, 0x5D, 0x83, 0xC4, 0x24}};
constexpr CodeSite bonus_list_is_placed{0x12CE9E, {0x5E, 0x5B, 0x83, 0xC4, 0x20}};

constexpr Field<PlacedWords> font_placed{0x4};
constexpr Field<PlacedWords> text_placed{0x108};
constexpr Field<PlacedWords> text_box_placed{0x424};
constexpr Field<PlacedWords> bonus_list_placed{0x24};

bool g_recording = false;
std::vector<Step> g_steps;

void record(const Step& step)
{
    if (g_recording && !menu_motion::replaying() && !std::ranges::contains(g_steps, step.object, &Step::object)) {
        g_steps.push_back(step);
    }
}

std::uintptr_t first_argument(const safetyhook::Context& ctx)
{
    return read<std::uintptr_t>(ctx.esp + sizeof(std::uintptr_t));
}

void on_font(safetyhook::Context& ctx)
{
    record({.object = ctx.ecx, .function = place_font.rva, .call{.ecx = ctx.ecx}, .placed = font_placed});
}

void on_text(safetyhook::Context& ctx)
{
    const std::uintptr_t text = first_argument(ctx);
    record({.object = text, .function = place_text.rva, .call{.first = text}, .placed = text_placed});
}

void on_text_box(safetyhook::Context& ctx)
{
    record({.object = ctx.edi, .function = place_text_box.rva, .call{.edi = ctx.edi}, .placed = text_box_placed});
}

void on_bonus_list(safetyhook::Context& ctx)
{
    record({.object = ctx.edi,
        .function = place_bonus_list.rva,
        .call{.eax = ctx.eax, .edi = ctx.edi, .first = first_argument(ctx)},
        .placed = bonus_list_placed});
}

void is_placed(std::uintptr_t object)
{
    const auto step = std::ranges::find(g_steps, object, &Step::object);
    if (!g_recording || step == g_steps.end()) {
        return;
    }
    if (menu_motion::replaying()) {
        step->placed_by_motion = true;
    } else {
        step->frame = step->placed.get(object);
    }
}

constexpr Field<std::uint8_t> text_is_shown{0x148};

void on_text_placed(safetyhook::Context& ctx)
{
    if (text_is_shown.get(ctx.ebp) != 0) {
        is_placed(ctx.ebp);
    }
}

void on_held_in_ebp_placed(safetyhook::Context& ctx)
{
    is_placed(ctx.ebp);
}

void on_held_in_edi_placed(safetyhook::Context& ctx)
{
    is_placed(ctx.edi);
}

void place_halfway(const Step& step)
{
    if (!step.placed_by_motion) {
        register_calls::eax_of_recorded_call(game::address(step.function), step.call);
    }
    PlacedWords halfway = step.placed.get(step.object);
    clip_follow::keep_later_changes(halfway, {.frame = *step.frame, .shown = step.shown});
    step.placed.set(step.object, halfway);
}

struct Hook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array hooks{
    Hook{place_font, on_font},
    Hook{place_text, on_text},
    Hook{place_text_box, on_text_box},
    Hook{place_bonus_list, on_bonus_list},
    Hook{font_is_placed, on_held_in_ebp_placed},
    Hook{text_is_placed, on_text_placed},
    Hook{narrow_text_is_placed, on_held_in_ebp_placed},
    Hook{text_box_is_placed, on_held_in_edi_placed},
    Hook{bonus_list_is_placed, on_held_in_edi_placed},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    if (!std::ranges::all_of(hooks, [](const Hook& hook) { return game::matches(hook.site); })) {
        return false;
    }
    std::ranges::transform(
        hooks, g_hooks.begin(), [](const Hook& hook) { return game::mid_hook_at(hook.site, hook.callback); });
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

void start_frame()
{
    g_steps.clear();
    g_recording = true;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(std::span{g_steps}, block, size);
}

void keep_shown()
{
    for (Step& step : g_steps) {
        if (step.object != 0) {
            step.shown = step.placed.get(step.object);
        }
    }
}

void show_half_a_frame_ahead()
{
    g_recording = false;
    for (const Step& step : g_steps) {
        if (step.object != 0 && step.frame) {
            place_halfway(step);
        }
    }
}

void show_frame_again()
{
    for (const Step& step : g_steps) {
        if (step.object != 0 && step.frame) {
            step.placed.set(step.object, step.shown);
        }
    }
}

}
