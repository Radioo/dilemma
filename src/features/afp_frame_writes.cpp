#include "features/afp_frame_writes.h"

#include "core/afp_clip_params.h"
#include "core/memory.h"
#include "features/afp_layer_layout.h"
#include "features/afp_layers.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::afp_frame_writes {

namespace {

namespace code = afp_layer_layout::code;
namespace layer = afp_layer_layout::layer;
namespace object = afp_layer_layout::object;

using ClipLookup = std::uintptr_t(__cdecl*)(std::uint32_t id);

constexpr std::array layer_setters{
    "afp_layer_set_position", "afp_layer_set_color", "afp_layer_set_acolor", "afp_layer_set_matrix"};

struct ClipState {
    std::uint32_t id;
    object::WrittenState state;
    std::uint32_t placed_fields;
};

struct LayerState {
    std::uint32_t id;
    layer::Matrix matrix;
    layer::Color color;
    std::uint32_t color_flags;
};

std::uintptr_t g_libafp = 0;
bool g_borrowing = false;
WrittenColors g_colors;
std::vector<ClipState> g_clips;
std::vector<LayerState> g_layers;
safetyhook::MidHook g_clip_hook;
std::array<safetyhook::MidHook, layer_setters.size()> g_layer_hooks;

constexpr std::uintptr_t mode_on_stack = 0x14;

WrittenColors::PlacedColor placed_color(std::uintptr_t clip)
{
    const bool placed = (object::placed_fields.get(clip) & object::placed_color) != 0;
    return placed ? WrittenColors::PlacedColor{object::color.get(clip)} : std::nullopt;
}

void on_clip_write(safetyhook::Context& ctx)
{
    const std::uint32_t id = object::id.get(ctx.ebp);
    if (afp_clip_params::writes_color(read<std::uint32_t>(ctx.esp + mode_on_stack))) {
        g_colors.written(id, placed_color(ctx.ebp));
    }
    if (g_borrowing && !std::ranges::contains(g_clips, id, &ClipState::id)) {
        g_clips.push_back({.id = id,
            .state = object::written_state.get(ctx.ebp),
            .placed_fields = object::placed_fields.get(ctx.ebp)});
    }
}

void on_layer_write(safetyhook::Context& ctx)
{
    const auto id = read<std::uint32_t>(ctx.esp + sizeof(std::uintptr_t));
    if (!g_borrowing || std::ranges::contains(g_layers, id, &LayerState::id)) {
        return;
    }
    const std::uintptr_t found = afp_layers::layer_of(g_libafp, id);
    if (found == 0) {
        return;
    }
    const std::uintptr_t color = layer::color.get(found);
    g_layers.push_back({.id = id,
        .matrix = layer::matrix.get(found),
        .color = color != 0 ? read<layer::Color>(color) : layer::plain_color,
        .color_flags = layer::color_flags.get(found) & layer::color_is_plain});
}

void put_back_clip(const ClipState& clip)
{
    const std::uintptr_t found = function_at<ClipLookup>(code::clip_lookup.address(g_libafp))(clip.id);
    if (found != 0) {
        object::written_state.set(found, clip.state);
        object::placed_fields.set(found, clip.placed_fields);
    }
}

void put_back_layer(const LayerState& state)
{
    const std::uintptr_t found = afp_layers::layer_of(g_libafp, state.id);
    if (found == 0) {
        return;
    }
    layer::matrix.set(found, state.matrix);
    const std::uintptr_t color = layer::color.get(found);
    if (color != 0) {
        write(color, state.color);
        layer::color_flags.set(found, (layer::color_flags.get(found) & ~layer::color_is_plain) | state.color_flags);
    }
}

}

bool install(HMODULE libafp)
{
    g_libafp = game::module_base(libafp);
    if (!code::clip_write.matches(g_libafp) || !code::clip_lookup.matches(g_libafp)) {
        return false;
    }
    g_clip_hook = game::mid_hook_address(code::clip_write.address(g_libafp), on_clip_write);
    std::ranges::transform(layer_setters, g_layer_hooks.begin(), [&](const char* name) {
        const auto* const setter = game::export_of<const void*>(libafp, name);
        return setter != nullptr ? game::mid_hook_address(address_of(setter), on_layer_write) : safetyhook::MidHook{};
    });
    return static_cast<bool>(g_clip_hook)
        && std::ranges::all_of(g_layer_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

void start_frame()
{
    g_colors.start_frame();
}

void start_drawing()
{
    g_colors.start_drawing();
}

WrittenColors::Choice color_of(std::uint32_t clip, PoseUse use)
{
    return g_colors.choose(clip, use);
}

void start_borrowing()
{
    g_colors.start_second_update();
    g_clips.clear();
    g_layers.clear();
    g_borrowing = true;
}

void put_back()
{
    g_borrowing = false;
    std::ranges::for_each(g_clips, put_back_clip);
    std::ranges::for_each(g_layers, put_back_layer);
}

}
