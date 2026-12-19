#include "games/gravity_wars/clip_followers.h"

#include "core/clip_follow.h"
#include "core/memory.h"
#include "features/afp_layer_layout.h"
#include "features/afp_layers.h"
#include "games/gravity_wars/field_pose.h"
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
namespace layer = afp_layer_layout::layer;

using GetParam = int(__cdecl*)(std::uint32_t clip, std::uint32_t mode, void* out);
using SetParam = int(__cdecl*)(std::uint32_t clip, std::uint32_t mode, const void* value);
using NextClip = int(__cdecl*)(int clip, int direction);
using SetLayerValues = int(__cdecl*)(std::uint32_t layer, const float* values);
using SetLayerColor = int(__cdecl*)(std::uint32_t layer, float red, float green, float blue, float alpha);
using SetRotation = int(__cdecl*)(float* out, const float* in, float angle);

struct Afp {
    std::uintptr_t base;
    GetParam get_param;
    SetParam set_param;
    NextClip next_clip;
    SetLayerValues set_position;
    SetLayerValues set_matrix;
    SetLayerColor set_color;
    SetRotation set_rotation;
};

namespace mode {
constexpr std::uint32_t scale = 0x1003;
constexpr std::uint32_t global_position = 0x1008;
constexpr std::uint32_t global_color = 0x100A;
constexpr std::uint32_t global_rotation = 0x100C;
constexpr std::uint32_t global_scale = 0x100D;
constexpr std::uint32_t anchor = 0x101B;
constexpr std::uint32_t mask = 0x1023;
}

constexpr int next_root = 6;
constexpr int success = 0;
constexpr std::size_t position_in_matrix = 12;
constexpr std::size_t turned_values = 6;
constexpr Field<std::uint32_t> clip_of_handle{0x100};
constexpr Field<std::uint32_t> layer_of_sprite{0x4};
constexpr Field<std::uint32_t> clip_of_sprite{0x108};
constexpr Field<std::int32_t> opacity_of_sprite{0x94};

struct Sprite {
    std::uint32_t layer = 0;
    std::uint32_t clip = 0;
    std::uint32_t followed_clip = 0;
    std::array<int, 2> offset{};
    bool restyled_after = false;
    bool keeps_shape = false;
    Placement frame;
    Placement frame_end;
};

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

Afp g_afp{};
bool g_recording = false;
std::vector<Sprite> g_sprites;
std::vector<Rotation> g_rotations;
std::vector<PaddedZero> g_zeros;
std::vector<Mask> g_masks;

template <typename T> std::optional<T> param(std::uint32_t clip, std::uint32_t what)
{
    T value{};
    return g_afp.get_param(clip, what, &value) == success ? std::optional{value} : std::nullopt;
}

std::optional<Placement> pose_of(std::uint32_t clip)
{
    const auto position = param<std::array<float, 2>>(clip, mode::global_position);
    const auto anchor = param<std::array<float, 2>>(clip, mode::anchor);
    const auto scale = param<std::array<float, 2>>(clip, mode::global_scale);
    const auto color = param<std::array<float, 4>>(clip, mode::global_color);
    if (!position || !anchor || !scale || !color) {
        return std::nullopt;
    }
    return Placement{.position = *position, .anchor = *anchor, .scale = *scale, .color = *color};
}

std::optional<Placement> shown_placement(const Sprite& sprite)
{
    const std::uintptr_t found = afp_layers::layer_of(g_afp.base, sprite.layer);
    const auto anchor = param<std::array<float, 2>>(sprite.clip, mode::anchor);
    const auto scale = param<std::array<float, 2>>(sprite.clip, mode::scale);
    if (found == 0 || !anchor || !scale) {
        return std::nullopt;
    }
    const layer::Matrix matrix = layer::matrix.get(found);
    const std::uintptr_t color_block = layer::color.get(found);
    const layer::Color color = color_block != 0 ? read<layer::Color>(color_block) : layer::plain_color;
    return Placement{.position{matrix[position_in_matrix], matrix[position_in_matrix + 1]},
        .anchor = *anchor,
        .scale = *scale,
        .color{color[0], color[1], color[2], color[3]}};
}

Placement placed_on_clip(const Sprite& sprite, const Placement& clip)
{
    const Placement placed = clip_follow::placed_on(clip, sprite.offset);
    return sprite.keeps_shape ? clip_follow::without_shape(placed) : placed;
}

void show(const Sprite& sprite, const Placement& from, const Placement& to)
{
    if (to.position != from.position) {
        g_afp.set_position(sprite.layer, to.position.data());
    }
    if (to.color != from.color) {
        g_afp.set_color(sprite.layer, to.color[0], to.color[1], to.color[2], to.color[3]);
    }
    if (to.anchor != from.anchor) {
        g_afp.set_param(sprite.clip, mode::anchor, to.anchor.data());
    }
    if (to.scale != from.scale) {
        for (int clip = static_cast<int>(sprite.clip); clip >= 0; clip = g_afp.next_clip(clip, next_root)) {
            g_afp.set_param(static_cast<std::uint32_t>(clip), mode::scale, to.scale.data());
        }
    }
}

void move_ahead(const Sprite& sprite)
{
    const std::optional<Placement> clip = pose_of(sprite.followed_clip);
    if (!clip) {
        return;
    }
    const Placement halfway = clip_follow::trailing(placed_on_clip(sprite, *clip), sprite.frame, sprite.frame_end);
    if (halfway == sprite.frame) {
        return;
    }
    if (const std::optional<Placement> shown = shown_placement(sprite)) {
        show(sprite, *shown,
            clip_follow::moved_along(
                *shown, {.frame = sprite.frame, .halfway = halfway, .restyled_after = sprite.restyled_after}));
    }
}

void turn_ahead(const Rotation& rotation)
{
    const std::optional<float> angle = param<float>(rotation.followed_clip, mode::global_rotation);
    const std::uintptr_t found = afp_layers::layer_of(g_afp.base, rotation.layer);
    if (!angle || *angle == rotation.frame || found == 0) {
        return;
    }
    const layer::Matrix matrix = layer::matrix.get(found);
    std::array<float, turned_values> turned{
        1.0F, 0.0F, 0.0F, 1.0F, matrix[position_in_matrix], matrix[position_in_matrix + 1]};
    g_afp.set_rotation(turned.data(), turned.data(), *angle);
    g_afp.set_matrix(rotation.layer, turned.data());
}

void fade_ahead(PaddedZero& zero)
{
    if (zero.object == 0) {
        return;
    }
    zero.shown = opacity_of_sprite.get(zero.object);
    if (const auto color = param<std::array<float, 4>>(zero.followed_clip, mode::global_color)) {
        opacity_of_sprite.set(zero.object, clip_follow::faded_percent(color->back(), zero.opacity));
    }
}

std::optional<int> left_of(std::uint32_t clip)
{
    const std::optional<Placement> pose = pose_of(clip);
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

void record_sprite(const Sprite& sprite)
{
    const std::optional<Placement> clip = g_recording ? pose_of(sprite.followed_clip) : std::nullopt;
    if (!clip) {
        return;
    }
    std::erase_if(g_sprites, [&](const Sprite& known) { return known.layer == sprite.layer; });
    g_sprites.push_back(sprite);
    g_sprites.back().frame = placed_on_clip(sprite, *clip);
    g_sprites.back().frame_end = g_sprites.back().frame;
}

constexpr std::array<std::uintptr_t, 3> restyling_callers{0x1AC3EE, 0x1AC422, 0x1ACC1A};

bool restyled_after(const safetyhook::Context& ctx)
{
    return std::ranges::contains(restyling_callers, read<std::uintptr_t>(ctx.esp) - game::base());
}

constexpr CodeSite place_on_clip{0x1BD200, {0x83, 0xEC, 0x48, 0x53, 0x8B}};
constexpr CodeSite place_behind_clip{0x1BD500, {0x8B, 0x87, 0x00, 0x01, 0x00}};
constexpr CodeSite turn_with_clip{0x74F4A, {0x8B, 0x81, 0x00, 0x01, 0x00}};
constexpr CodeSite scroll_speed_sign_placed{0x1B7B6, {0xE8, 0x35, 0xC0, 0xFF, 0xFF}};
constexpr CodeSite gauge_masked{0x13C430, {0xE8, 0xEB, 0x5C, 0x0A, 0x00}};
constexpr CodeSite zero_faded{0x1AD7DC, {0x8B, 0x80, 0x00, 0x01, 0x00}};

void on_placed_on_clip(safetyhook::Context& ctx)
{
    const auto arguments = read<std::array<std::uint32_t, 5>>(ctx.esp);
    record_sprite({.layer = layer_of_sprite.get(ctx.esi),
        .clip = clip_of_sprite.get(ctx.esi),
        .followed_clip = clip_of_handle.get(arguments[1]),
        .offset{static_cast<int>(arguments[3]), static_cast<int>(arguments[4])},
        .restyled_after = restyled_after(ctx)});
}

void on_placed_behind_clip(safetyhook::Context& ctx)
{
    const auto arguments = read<std::array<std::uint32_t, 4>>(ctx.esp);
    record_sprite({.layer = layer_of_sprite.get(ctx.esi),
        .clip = clip_of_sprite.get(ctx.esi),
        .followed_clip = clip_of_handle.get(ctx.edi),
        .offset{static_cast<int>(arguments[2]), static_cast<int>(arguments[3])},
        .restyled_after = restyled_after(ctx)});
}

void on_turned_with_clip(safetyhook::Context& ctx)
{
    const std::uint32_t clip = clip_of_handle.get(ctx.ecx);
    const std::optional<float> angle = g_recording ? param<float>(clip, mode::global_rotation) : std::nullopt;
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
        record_sprite({.layer = layer_of_sprite.get(sprite),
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

struct Hook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array hooks{
    Hook{place_on_clip, on_placed_on_clip},
    Hook{place_behind_clip, on_placed_behind_clip},
    Hook{turn_with_clip, on_turned_with_clip},
    Hook{scroll_speed_sign_placed, on_scroll_speed_sign_placed},
    Hook{gauge_masked, on_gauge_masked},
    Hook{zero_faded, on_zero_faded},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

Afp exports_of(HMODULE libafp)
{
    return {.base = game::module_base(libafp),
        .get_param = game::export_of<GetParam>(libafp, "afp_mc_get_param"),
        .set_param = game::export_of<SetParam>(libafp, "afp_mc_set_param"),
        .next_clip = game::export_of<NextClip>(libafp, "afp_mc_traversal"),
        .set_position = game::export_of<SetLayerValues>(libafp, "afp_layer_set_position"),
        .set_matrix = game::export_of<SetLayerValues>(libafp, "afp_layer_set_matrix"),
        .set_color = game::export_of<SetLayerColor>(libafp, "afp_layer_set_color"),
        .set_rotation = game::export_of<SetRotation>(libafp, "afp_matrix_set_rotate")};
}

bool complete(const Afp& afp)
{
    return afp.get_param != nullptr && afp.set_param != nullptr && afp.next_clip != nullptr
        && afp.set_position != nullptr && afp.set_matrix != nullptr && afp.set_color != nullptr
        && afp.set_rotation != nullptr;
}

}

bool install(HMODULE libafp)
{
    g_afp = exports_of(libafp);
    if (!complete(g_afp) || !std::ranges::all_of(hooks, [](const Hook& hook) { return game::matches(hook.site); })) {
        return false;
    }
    std::ranges::transform(
        hooks, g_hooks.begin(), [](const Hook& hook) { return game::mid_hook_at(hook.site, hook.callback); });
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

void start_frame()
{
    g_sprites.clear();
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
    for (Sprite& sprite : g_sprites) {
        if (const std::optional<Placement> clip = pose_of(sprite.followed_clip)) {
            sprite.frame_end = placed_on_clip(sprite, *clip);
        }
    }
}

void show_half_a_frame_ahead()
{
    g_recording = false;
    std::ranges::for_each(g_rotations, turn_ahead);
    std::ranges::for_each(g_sprites, move_ahead);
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
