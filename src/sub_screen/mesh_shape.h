#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

struct ShapePoint {
    float x = 0.0F;
    float y = 0.0F;
    float u = 0.0F;
    float v = 0.0F;

    bool operator==(const ShapePoint&) const = default;
};

struct MeshShape {
    std::array<ShapePoint, 4> corners{};
    std::string image;
    bool image_relative = false;
    std::array<float, 4> color{1.0F, 1.0F, 1.0F, 1.0F};
};

[[nodiscard]] MeshShape read_mesh_shape(std::span<const std::uint8_t> bytes);

}
