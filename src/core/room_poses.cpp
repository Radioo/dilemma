#include "core/room_poses.h"

#include <algorithm>
#include <cstdlib>
#include <numeric>

namespace dilemma::room_poses {

namespace {

constexpr int frames_per_card = 8;
constexpr int slide_ends_below = 10;
constexpr int row_height = 380;
constexpr int scroll_length = 210;
constexpr int first_scroll_frame = 30;

}

std::optional<CardPose> row_card_halfway(const RowCard& card)
{
    const int step = (card.destination - card.rest) / frames_per_card;
    if (step == 0) {
        return std::nullopt;
    }
    const bool arrives = std::abs(card.destination - card.shown) < std::abs(step);
    const int next_x = arrives ? card.destination : card.shown + step;
    const float scale_step = (card.destination_scale - card.rest_scale) / static_cast<float>(frames_per_card);
    const float next_scale = arrives ? card.destination_scale : card.scale + scale_step;
    return CardPose{.x = std::midpoint(card.shown, next_x), .scale = std::midpoint(card.scale, next_scale)};
}

int slide_offset_halfway(const Slide& slide)
{
    const int next = slide.offset + slide.speed;
    const bool ends = std::abs(next) < slide_ends_below;
    return std::midpoint(slide.offset, ends ? 0 : next);
}

int scroll_frame(const Scroll& scroll, int slide_offset)
{
    const int rows = std::max(scroll.rows, 1);
    const int row = (scroll.row + slide_offset / row_height) % rows;
    const int distance = std::abs(slide_offset - row_height * (row < 0 ? row + rows : row));
    return first_scroll_frame + scroll_length * distance / (row_height * rows);
}

}
