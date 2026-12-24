#include "sub_screen/main_screen_place.h"

#include "sub_screen/quad_renderer.h"

#include <algorithm>

namespace dilemma::sub_screen {

namespace {

float share(float distance, int length)
{
    return length > 0 ? std::clamp(distance / static_cast<float>(length), 0.0F, 1.0F) : 0.0F;
}

Point turned_back(Turn turn, const Point& at)
{
    switch (turn) {
    case Turn::quarter:
        return {.x = at.y, .y = 1.0F - at.x};
    case Turn::half:
        return {.x = 1.0F - at.x, .y = 1.0F - at.y};
    case Turn::three_quarters:
        return {.x = 1.0F - at.y, .y = at.x};
    case Turn::none:
        break;
    }
    return at;
}

}

Point panel_point(const MainScreen& screen, const Point& touched)
{
    const Point on_main{.x = share(touched.x - static_cast<float>(screen.area.left), screen.area.width),
        .y = share(touched.y - static_cast<float>(screen.area.top), screen.area.height)};
    const Point on_panel = turned_back(screen.turn, on_main);
    return {.x = on_panel.x * screen_width, .y = on_panel.y * screen_height};
}

}
