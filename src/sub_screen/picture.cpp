#include "sub_screen/picture.h"

#include "core/units.h"

#include <algorithm>

namespace dilemma::sub_screen {

namespace {

constexpr float edge_pixel = 1.0F;

float between(float first, float last, float part)
{
    return first + (last - first) * part;
}

}

Corners without_edge_pixels(const Corners& image)
{
    const Box inner{edge_pixel, edge_pixel, image.back().x - edge_pixel, image.back().y - edge_pixel};
    return placed_part({.corners = image}, {.place = inner, .source = inner}).corners;
}

Box bounds_of(const Pictures& pictures)
{
    Box bounds;
    for (const Picture& picture : pictures) {
        for (const ShapePoint& corner : picture.corners) {
            bounds.right = std::max(bounds.right, corner.x);
            bounds.bottom = std::max(bounds.bottom, corner.y);
        }
    }
    return bounds;
}

Pictures fitted(Pictures pictures, const Point& center, const PictureRoom& room)
{
    const Box bounds = bounds_of(pictures);
    if (bounds.right <= 0.0F || bounds.bottom <= 0.0F) {
        return {};
    }
    const float scale = std::min({room.width / bounds.right, room.height / bounds.bottom, room.most_scale});
    for (Picture& picture : pictures) {
        for (ShapePoint& corner : picture.corners) {
            corner.x = center.x + (corner.x - bounds.right * units::half) * scale;
            corner.y = center.y + (corner.y - bounds.bottom * units::half) * scale;
        }
    }
    return pictures;
}

Picture placed_part(const Picture& image, const ImagePart& part)
{
    const ShapePoint& first = image.corners.front();
    const ShapePoint& last = image.corners.back();
    const Box source = part.source.value_or(Box{.right = last.x, .bottom = last.y});
    const auto u_at = [&](float x) { return between(first.u, last.u, x / last.x); };
    const auto v_at = [&](float y) { return between(first.v, last.v, y / last.y); };
    const Box& place = part.place;
    return {.corners{{{place.left, place.top, u_at(source.left), v_at(source.top)},
                {place.right, place.top, u_at(source.right), v_at(source.top)},
                {place.left, place.bottom, u_at(source.left), v_at(source.bottom)},
                {place.right, place.bottom, u_at(source.right), v_at(source.bottom)}}},
        .sheet = image.sheet,
        .color = part.color,
        .paint = part.paint};
}

}
