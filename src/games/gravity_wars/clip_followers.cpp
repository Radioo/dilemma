#include "games/gravity_wars/clip_followers.h"

#include "core/clip_follow.h"
#include "core/field_pose.h"
#include "core/memory.h"
#include "features/afp_layer_layout.h"
#include "features/afp_layers.h"
#include "features/clip_sprites.h"
#include "games/gravity_wars/edition_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <span>
#include <vector>

namespace dilemma::gravity_wars::clip_followers {

namespace {

using clip_follow::Placement;
using clip_sprites::Afp;
using clip_sprites::param;
namespace layer = afp_layer_layout::layer;

using SetRotation = int(__cdecl*)(float* out, const float* in, float angle);

struct Turning {
    clip_sprites::SetLayerValues set_matrix = nullptr;
    SetRotation set_rotation = nullptr;
};

namespace mode {
constexpr std::uint32_t global_rotation = 0x100C;
constexpr std::uint32_t mask = 0x1023;
}

constexpr std::size_t position_in_matrix = 12;
constexpr std::size_t turned_values = 6;
constexpr Field<std::uint32_t> clip_of_handle{0x100};
constexpr Field<std::uint32_t> layer_of_sprite{0x4};
constexpr Field<std::uint32_t> clip_of_sprite{0x108};
constexpr Field<std::int32_t> opacity_of_sprite{0x94};

struct Rotation {
    std::uint32_t layer = 0;
    std::uint32_t followed_clip = 0;
    float frame = 0.0F;
};

struct Mask {
    std::uint32_t clip = 0;
    std::array<int, 4> rectangle{};
    int frame_left = 0;
};

struct PaddedZero {
    std::uintptr_t object = 0;
    std::uint32_t followed_clip = 0;
    int opacity = 0;
    int shown = 0;
};

Afp g_afp;
Turning g_turning;
bool g_recording = false;
std::vector<Rotation> g_rotations;
std::vector<PaddedZero> g_zeros;
std::vector<Mask> g_masks;

void turn_ahead(const Rotation& rotation)
{
    const std::optional<float> angle = param<float>(g_afp, rotation.followed_clip, mode::global_rotation);
    const std::uintptr_t found = afp_layers::layer_of(g_afp.base, rotation.layer);
    if (!angle || *angle == rotation.frame || found == 0) {
        return;
    }
    const afp_pose::Matrix3d matrix = layer::matrix.get(found);
    std::array<float, turned_values> turned{
        1.0F, 0.0F, 0.0F, 1.0F, matrix[position_in_matrix], matrix[position_in_matrix + 1]};
    g_turning.set_rotation(turned.data(), turned.data(), *angle);
    g_turning.set_matrix(rotation.layer, turned.data());
}

void fade_ahead(PaddedZero& zero)
{
    if (zero.object == 0) {
        return;
    }
    zero.shown = opacity_of_sprite.get(zero.object);
    if (const auto color = param<std::array<float, 4>>(g_afp, zero.followed_clip, clip_sprites::mode::global_color)) {
        opacity_of_sprite.set(zero.object, clip_follow::faded_percent(color->back(), zero.opacity));
    }
}

std::optional<int> left_of(std::uint32_t clip)
{
    const std::optional<Placement> pose = clip_sprites::pose_of(clip);
    if (!pose) {
        return std::nullopt;
    }
    const Placement placed = clip_follow::placed_on(*pose, {});
    return static_cast<int>(placed.position[0] - placed.anchor[0]);
}

void mask_ahead(const Mask& mask)
{
    const std::optional<int> left = left_of(mask.clip);
    if (left && *left != mask.frame_left) {
        std::array<int, 4> rectangle = mask.rectangle;
        rectangle[0] += *left - mask.frame_left;
        g_afp.set_param(mask.clip, mode::mask, rectangle.data());
    }
}

constexpr PerEdition<std::array<std::uintptr_t, 3>> restyling_callers{
    .gravity_wars{0x1AC3EE, 0x1AC422, 0x1ACC1A},
    .heavenly_haven{0x1EEE8E, 0x1EEEC2, 0x1EFA6A},
};

bool restyled_after(const safetyhook::Context& ctx)
{
    return std::ranges::contains(*restyling_callers, read<std::uintptr_t>(ctx.esp) - game::base());
}

constexpr PerEdition<CodeSite> place_on_clip{
    .gravity_wars{0x1BD200, {0x83, 0xEC, 0x48, 0x53, 0x8B}},
    .heavenly_haven{0x202030, {0x83, 0xEC, 0x48, 0x53, 0x8B}},
};
constexpr PerEdition<CodeSite> place_behind_clip{
    .gravity_wars{0x1BD500, {0x8B, 0x87, 0x00, 0x01, 0x00}},
    .heavenly_haven{0x202330, {0x8B, 0x87, 0x00, 0x01, 0x00}},
};
constexpr PerEdition<CodeSite> turn_with_clip{
    .gravity_wars{0x74F4A, {0x8B, 0x81, 0x00, 0x01, 0x00}},
    .heavenly_haven{0x77D0A, {0x8B, 0x81, 0x00, 0x01, 0x00}},
};
constexpr PerEdition<CodeSite> scroll_speed_sign_placed{
    .gravity_wars{0x1B7B6, {0xE8, 0x35, 0xC0, 0xFF, 0xFF}},
    .heavenly_haven{0x1B0A0, {0xE8, 0xDB, 0xBE, 0xFF, 0xFF}},
};
constexpr PerEdition<CodeSite> gauge_masked{
    .gravity_wars{0x13C430, {0xE8, 0xEB, 0x5C, 0x0A, 0x00}},
    .heavenly_haven = not_in_this_edition,
};
constexpr PerEdition<CodeSite> zero_faded{
    .gravity_wars{0x1AD7DC, {0x8B, 0x80, 0x00, 0x01, 0x00}},
    .heavenly_haven = not_in_this_edition,
};

void on_placed_on_clip(safetyhook::Context& ctx)
{
    const auto arguments = read<std::array<std::uint32_t, 5>>(ctx.esp);
    clip_sprites::record({.layer = layer_of_sprite.get(ctx.esi),
        .clip = clip_of_sprite.get(ctx.esi),
        .followed_clip = clip_of_handle.get(arguments[1]),
        .offset{static_cast<int>(arguments[3]), static_cast<int>(arguments[4])},
        .restyled_after = restyled_after(ctx)});
}

void on_placed_behind_clip(safetyhook::Context& ctx)
{
    const auto arguments = read<std::array<std::uint32_t, 4>>(ctx.esp);
    clip_sprites::record({.layer = layer_of_sprite.get(ctx.esi),
        .clip = clip_of_sprite.get(ctx.esi),
        .followed_clip = clip_of_handle.get(ctx.edi),
        .offset{static_cast<int>(arguments[2]), static_cast<int>(arguments[3])},
        .restyled_after = restyled_after(ctx)});
}

void on_turned_with_clip(safetyhook::Context& ctx)
{
    const std::uint32_t clip = clip_of_handle.get(ctx.ecx);
    const std::optional<float> angle = g_recording ? param<float>(g_afp, clip, mode::global_rotation) : std::nullopt;
    if (angle) {
        g_rotations.push_back({.layer = layer_of_sprite.get(ctx.esi), .followed_clip = clip, .frame = *angle});
    }
}

constexpr std::uintptr_t scroll_speed_clip_on_stack = 0x28;
constexpr std::array<Field<std::uintptr_t>, 2> scroll_speed_signs{
    Field<std::uintptr_t>{0x38}, Field<std::uintptr_t>{0x3C}};

void on_scroll_speed_sign_placed(safetyhook::Context& ctx)
{
    const std::uint32_t clip = clip_of_handle.get(read<std::uintptr_t>(ctx.esp + scroll_speed_clip_on_stack));
    for (const auto& sign : scroll_speed_signs) {
        const std::uintptr_t sprite = sign.get(ctx.ebx);
        clip_sprites::record({.layer = layer_of_sprite.get(sprite),
            .clip = clip_of_sprite.get(sprite),
            .followed_clip = clip,
            .keeps_shape = true});
    }
}

void on_gauge_masked(safetyhook::Context& ctx)
{
    const auto arguments = read<std::array<std::uint32_t, 3>>(ctx.esp);
    const std::uint32_t clip = clip_of_handle.get(arguments[0]);
    if (const std::optional<int> left = g_recording ? left_of(clip) : std::nullopt) {
        g_masks.push_back({.clip = clip,
            .rectangle{static_cast<int>(ctx.eax), static_cast<int>(ctx.ecx), static_cast<int>(arguments[1]),
                static_cast<int>(arguments[2])},
            .frame_left = *left});
    }
}

constexpr Field<std::int32_t> zero_opacity{0x5E4};

void on_zero_faded(safetyhook::Context& ctx)
{
    if (g_recording) {
        g_zeros.push_back({.object = read<std::uintptr_t>(ctx.ebx),
            .followed_clip = clip_of_handle.get(ctx.eax),
            .opacity = zero_opacity.get(ctx.edi)});
    }
}

constexpr std::array hooks{
    EditionHook{place_on_clip, on_placed_on_clip},
    EditionHook{place_behind_clip, on_placed_behind_clip},
    EditionHook{turn_with_clip, on_turned_with_clip},
    EditionHook{scroll_speed_sign_placed, on_scroll_speed_sign_placed},
    EditionHook{gauge_masked, on_gauge_masked},
    EditionHook{zero_faded, on_zero_faded},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

Afp afp_of(HMODULE libafp)
{
    return {.base = game::module_base(libafp),
        .get_param = game::export_of<clip_sprites::GetParam>(libafp, "afp_mc_get_param"),
        .set_param = game::export_of<clip_sprites::SetParam>(libafp, "afp_mc_set_param"),
        .next_clip = game::export_of<clip_sprites::NextClip>(libafp, "afp_mc_traversal"),
        .set_position = game::export_of<clip_sprites::SetLayerValues>(libafp, "afp_layer_set_position"),
        .set_color = game::export_of<clip_sprites::SetLayerColor>(libafp, "afp_layer_set_color")};
}

}

bool install(HMODULE libafp)
{
    g_afp = afp_of(libafp);
    g_turning = {.set_matrix = game::export_of<clip_sprites::SetLayerValues>(libafp, "afp_layer_set_matrix"),
        .set_rotation = game::export_of<SetRotation>(libafp, "afp_matrix_set_rotate")};
    return clip_sprites::install(g_afp) && g_turning.set_matrix != nullptr && g_turning.set_rotation != nullptr
        && edition_hooks::install(hooks, g_hooks);
}

void start_frame()
{
    clip_sprites::start_frame();
    g_rotations.clear();
    g_zeros.clear();
    g_masks.clear();
    g_recording = true;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(std::span{g_zeros}, block, size);
}

void frame_moved()
{
    clip_sprites::frame_moved();
}

void show_half_a_frame_ahead()
{
    g_recording = false;
    std::ranges::for_each(g_rotations, turn_ahead);
    clip_sprites::show_half_a_frame_ahead();
    std::ranges::for_each(g_zeros, fade_ahead);
    std::ranges::for_each(g_masks, mask_ahead);
}

void show_frame_again()
{
    for (const Mask& mask : g_masks) {
        g_afp.set_param(mask.clip, mode::mask, mask.rectangle.data());
    }
    for (const PaddedZero& zero : g_zeros) {
        if (zero.object != 0) {
            opacity_of_sprite.set(zero.object, zero.shown);
        }
    }
}

}
