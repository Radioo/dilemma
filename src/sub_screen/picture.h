#pragma once

#include "core/afp_math.h"
#include "sub_screen/mesh_shape.h"
#include "sub_screen/movie.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

enum class Paint {
    plain,
    added,
    lettering,
    glowing,
    greyed,
    inked
};

using Corners = std::array<ShapePoint, 4>;

struct Picture {
    Corners corners{};
    std::optional<std::size_t> sheet;
    afp_math::Channels color{1.0F, 1.0F, 1.0F, 1.0F};
    Paint paint = Paint::plain;
};

using Pictures = std::vector<Picture>;

struct ImagePart {
    std::string image;
    Box place;
    std::optional<Box> source;
    afp_math::Channels color{1.0F, 1.0F, 1.0F, 1.0F};
    Paint paint = Paint::plain;
};

using ImageParts = std::vector<ImagePart>;

struct PictureRoom {
    float width = 0.0F;
    float height = 0.0F;
    float most_scale = 1.0F;
};

[[nodiscard]] Corners without_edge_pixels(const Corners& image);
[[nodiscard]] Box bounds_of(const Pictures& pictures);
[[nodiscard]] Pictures fitted(Pictures pictures, const Point& center, const PictureRoom& room);
[[nodiscard]] Picture placed_part(const Picture& image, const ImagePart& part);

}
