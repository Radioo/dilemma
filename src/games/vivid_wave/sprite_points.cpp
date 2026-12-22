#include "games/vivid_wave/sprite_points.h"

#include "core/clip_follow.h"
#include "features/clip_sprites.h"
#include "hook/game_module.h"

#include <array>

namespace dilemma::vivid_wave::sprite_points {

namespace {

using menu_poses::Point;

clip_sprites::SetLayerValues g_set_position = nullptr;

}

bool install(HMODULE afp_core)
{
    g_set_position = game::export_of<clip_sprites::SetLayerValues>(afp_core, "XCd229cc00002e");
    return g_set_position != nullptr;
}

void place(std::uint32_t layer, const Point& point)
{
    const std::array position{static_cast<float>(point.x), static_cast<float>(point.y)};
    g_set_position(layer, position.data());
}

std::optional<Point> point_of(std::uint32_t clip)
{
    const std::optional<clip_follow::Placement> pose = clip_sprites::pose_of(clip);
    if (!pose) {
        return std::nullopt;
    }
    const clip_follow::Placement placed = clip_follow::placed_on(*pose, {});
    return Point{.x = static_cast<int>(placed.position[0]), .y = static_cast<int>(placed.position[1])};
}

}
