#include "features/laser_places.h"

#include "core/quad_vertices.h"
#include "hook/game_module.h"

namespace dilemma::laser_places {

namespace {

constexpr Field<std::uintptr_t> lasers_argument{0x4};
constexpr std::uintptr_t first_far_vertex = 0;
constexpr std::uintptr_t first_near_vertex = 2;

Sites g_sites;
safetyhook::MidHook g_draw_quad_hook;

void on_draw_quad(safetyhook::Context& ctx)
{
    const std::uintptr_t section = ctx.*g_sites.section;
    const QuadVertices quad{ctx.eax};
    const LaserEnds ends = exact_laser(g_sites.scroll(lasers_argument.get(ctx.esp)),
        {.place = g_sites.place.get(section), .length = g_sites.length.get(section)},
        {.far_end = quad.y(first_far_vertex), .near_end = quad.y(first_near_vertex)});
    for (std::uintptr_t vertex = 0; vertex < QuadVertices::count; ++vertex) {
        quad.set_y(vertex, vertex < first_near_vertex ? ends.far_end : ends.near_end);
    }
}

}

bool install(const Sites& sites)
{
    if (!game::matches(sites.draw_quad)) {
        return false;
    }
    g_sites = sites;
    g_draw_quad_hook = game::mid_hook_at(sites.draw_quad, on_draw_quad);
    return static_cast<bool>(g_draw_quad_hook);
}

}
