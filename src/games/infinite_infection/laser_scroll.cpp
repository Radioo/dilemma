#include "games/infinite_infection/laser_scroll.h"

#include "features/laser_places.h"

#include <cstdint>

namespace dilemma::infinite_infection::laser_scroll {

namespace {

constexpr Field<std::uint16_t> scroll_speed{0x2CF8};
constexpr Field<double> scroll{0x2D08};
constexpr double pixels_per_step_per_speed = 0.0625;
constexpr double judgement_line = 972.0;

LaneScroll scroll_of(std::uintptr_t lasers)
{
    return {.now = scroll.get(lasers),
        .pixels_per_step = scroll_speed.get(lasers) * pixels_per_step_per_speed,
        .judgement_line = judgement_line};
}

constexpr laser_places::Sites sites{
    .draw_quad{0x83980, {0x6A, 0x00, 0x50, 0x8B, 0x44}},
    .section = &safetyhook::Context::esi,
    .place{0x8},
    .length{0x18},
    .scroll = scroll_of,
};

}

bool install()
{
    return laser_places::install(sites);
}

}
