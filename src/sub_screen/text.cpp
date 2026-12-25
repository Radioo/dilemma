#include "sub_screen/text.h"

#include "core/units.h"

#include <algorithm>
#include <cmath>

namespace dilemma::sub_screen {

namespace {

float part_before(Align align)
{
    switch (align) {
    case Align::left:
        return 0.0F;
    case Align::right:
        return 1.0F;
    case Align::center:
        break;
    }
    return units::half;
}

}

float width_of(const Text& text)
{
    float width = 0.0F;
    for (const Glyph& glyph : text) {
        width += glyph.advance;
    }
    return width;
}

namespace {

void squeeze(Pictures& pictures, float factor)
{
    for (Picture& picture : pictures) {
        for (ShapePoint& corner : picture.corners) {
            corner.x *= factor;
        }
    }
}

void move_to_center(Pictures& pictures, const Point& center)
{
    const Box bounds = bounds_of(pictures);
    const float left = std::floor(center.x - bounds.right * units::half);
    const float top = std::floor(center.y - bounds.bottom * units::half);
    for (Picture& picture : pictures) {
        for (ShapePoint& corner : picture.corners) {
            corner.x += left;
            corner.y += top;
        }
    }
}

}

Pictures written(const Text& text, const Point& center, float most_width)
{
    Pictures pictures;
    float pen = text.empty() ? 0.0F : text.front().start;
    float width = 0.0F;
    for (const Glyph& glyph : text) {
        Picture& picture = pictures.emplace_back(glyph.picture);
        for (ShapePoint& corner : picture.corners) {
            corner.x += pen - glyph.start;
            width = std::max(width, corner.x);
        }
        pen += glyph.advance;
    }
    if (width > most_width) {
        squeeze(pictures, most_width / width);
    }
    move_to_center(pictures, center);
    return pictures;
}

void draw_text(DrawList& list, const Text& text, const TextPlace& place)
{
    float pen = std::round(place.at.x - width_of(text) * part_before(place.align));
    for (const Glyph& glyph : text) {
        Quad quad{.corners = glyph.picture.corners, .sheet = glyph.picture.sheet, .color = place.color};
        const float top = std::round(place.at.y - glyph.picture.corners.back().y * units::half);
        for (ShapePoint& corner : quad.corners) {
            corner.x += pen - glyph.start;
            corner.y += top;
        }
        list.push_back(quad);
        pen += glyph.advance;
    }
}

}
