#pragma once

#include <cstdint>
#include <optional>

namespace dilemma::room_poses {

struct RowCard {
    int shown;
    int rest;
    int destination;
    float scale;
    float rest_scale;
    float destination_scale;
};

struct CardPose {
    int x;
    float scale;

    bool operator==(const CardPose&) const = default;
};

struct Slide {
    std::int32_t speed;
    std::int32_t offset;
};

struct Scroll {
    int row;
    int rows;
};

[[nodiscard]] std::optional<CardPose> row_card_halfway(const RowCard& card);
[[nodiscard]] int slide_offset_halfway(const Slide& slide);
[[nodiscard]] int scroll_frame(const Scroll& scroll, int slide_offset);

}
