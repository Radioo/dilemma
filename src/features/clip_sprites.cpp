#include "features/clip_sprites.h"

#include "features/afp_layer_layout.h"
#include "features/afp_layers.h"

#include <algorithm>
#include <vector>

namespace dilemma::clip_sprites {

namespace {

using clip_follow::Placement;
namespace layer = afp_layer_layout::layer;

constexpr int next_root = 6;
constexpr std::size_t position_in_matrix = 12;

struct FollowingSprite {
    Sprite sprite;
    Placement frame;
    Placement frame_end;
};

Afp g_afp;
bool g_recording = false;
std::vector<FollowingSprite> g_sprites;

std::optional<Placement> shown_placement(const Sprite& sprite)
{
    const std::uintptr_t found = afp_layers::layer_of(g_afp.base, sprite.layer);
    const auto anchor = param<std::array<float, 2>>(g_afp, sprite.clip, mode::anchor);
    const auto scale = param<std::array<float, 2>>(g_afp, sprite.clip, mode::scale);
    if (found == 0 || !anchor || !scale) {
        return std::nullopt;
    }
    const afp_pose::Matrix3d matrix = layer::matrix.get(found);
    const std::uintptr_t color_block = layer::color.get(found);
    const afp_pose::ColorTransform color
        = color_block != 0 ? read<afp_pose::ColorTransform>(color_block) : afp_pose::identity_color;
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

void move_ahead(const FollowingSprite& following)
{
    const Sprite& sprite = following.sprite;
    const std::optional<Placement> clip = pose_of(sprite.followed_clip);
    if (!clip) {
        return;
    }
    const Placement halfway
        = clip_follow::trailing(placed_on_clip(sprite, *clip), following.frame, following.frame_end);
    if (halfway == following.frame) {
        return;
    }
    if (const std::optional<Placement> shown = shown_placement(sprite)) {
        show(sprite, *shown,
            clip_follow::moved_along(
                *shown, {.frame = following.frame, .halfway = halfway, .restyled_after = sprite.restyled_after}));
    }
}

}

bool install(const Afp& afp)
{
    g_afp = afp;
    return afp.get_param != nullptr && afp.set_param != nullptr && afp.next_clip != nullptr
        && afp.set_position != nullptr && afp.set_color != nullptr;
}

std::optional<Placement> pose_of(std::uint32_t clip)
{
    const auto position = param<std::array<float, 2>>(g_afp, clip, mode::global_position);
    const auto anchor = param<std::array<float, 2>>(g_afp, clip, mode::anchor);
    const auto scale = param<std::array<float, 2>>(g_afp, clip, mode::global_scale);
    const auto color = param<std::array<float, 4>>(g_afp, clip, mode::global_color);
    if (!position || !anchor || !scale || !color) {
        return std::nullopt;
    }
    return Placement{.position = *position, .anchor = *anchor, .scale = *scale, .color = *color};
}

void start_frame()
{
    g_sprites.clear();
    g_recording = true;
}

void record(const Sprite& sprite)
{
    const std::optional<Placement> clip = g_recording ? pose_of(sprite.followed_clip) : std::nullopt;
    if (!clip) {
        return;
    }
    std::erase_if(g_sprites, [&](const FollowingSprite& known) { return known.sprite.layer == sprite.layer; });
    const Placement placed = placed_on_clip(sprite, *clip);
    g_sprites.push_back({.sprite = sprite, .frame = placed, .frame_end = placed});
}

void frame_moved()
{
    for (FollowingSprite& following : g_sprites) {
        if (const std::optional<Placement> clip = pose_of(following.sprite.followed_clip)) {
            following.frame_end = placed_on_clip(following.sprite, *clip);
        }
    }
}

void show_half_a_frame_ahead()
{
    g_recording = false;
    std::ranges::for_each(g_sprites, move_ahead);
}

}
