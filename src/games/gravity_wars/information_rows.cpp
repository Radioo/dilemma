#include "games/gravity_wars/information_rows.h"

#include "core/memory.h"
#include "features/afp_layer_layout.h"
#include "features/afp_layers.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/menu_motion.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <numeric>
#include <optional>
#include <vector>

namespace dilemma::gravity_wars::information_rows {

namespace {

namespace layer = afp_layer_layout::layer;

using SetLayerColor = int(__cdecl*)(std::uint32_t layer, float red, float green, float blue, float alpha);

struct Row {
    std::uint32_t layer = 0;
    afp_pose::ColorTransform before{};
};

constexpr PerEdition<CodeSite> row_colored{
    .gravity_wars{0x792FD, {0x8B, 0x10, 0x5F, 0x8B, 0xC8}},
    .heavenly_haven{0x7C24D, {0x8B, 0x10, 0x5F, 0x8B, 0xC8}},
};
constexpr Field<std::uint32_t> layer_of_sprite{0x4};

std::uintptr_t g_libafp = 0;
SetLayerColor g_set_color = nullptr;
std::vector<Row> g_rows;
safetyhook::MidHook g_hook;

std::optional<afp_pose::ColorTransform> color_of(std::uint32_t id)
{
    const std::uintptr_t found = afp_layers::layer_of(g_libafp, id);
    if (found == 0) {
        return std::nullopt;
    }
    const std::uintptr_t color = layer::color.get(found);
    return color != 0 ? read<afp_pose::ColorTransform>(color) : afp_pose::identity_color;
}

void on_row_colored(safetyhook::Context& ctx)
{
    if (menu_motion::replaying()) {
        return;
    }
    const std::uint32_t id = layer_of_sprite.get(ctx.eax);
    if (const std::optional<afp_pose::ColorTransform> before = color_of(id)) {
        g_rows.push_back({.layer = id, .before = *before});
    }
}

}

bool install(HMODULE libafp)
{
    g_libafp = game::module_base(libafp);
    g_set_color = game::export_of<SetLayerColor>(libafp, "afp_layer_set_color");
    if (g_set_color == nullptr || !game::matches(*row_colored)) {
        return false;
    }
    g_hook = game::mid_hook_at(*row_colored, on_row_colored);
    return static_cast<bool>(g_hook);
}

void start_frame()
{
    g_rows.clear();
}

void show_between_frames()
{
    for (const Row& row : g_rows) {
        const std::optional<afp_pose::ColorTransform> now = color_of(row.layer);
        if (now && *now != row.before) {
            const afp_pose::ColorTransform& before = row.before;
            g_set_color(row.layer, std::midpoint(before[0], (*now)[0]), std::midpoint(before[1], (*now)[1]),
                std::midpoint(before[2], (*now)[2]), std::midpoint(before[3], (*now)[3]));
        }
    }
}

}
