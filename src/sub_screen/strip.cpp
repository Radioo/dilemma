#include "sub_screen/strip.h"

namespace dilemma::sub_screen {

ImageParts strip(const Strip& strip, const Box& place)
{
    const float left = place.left + (strip.left_end - strip.source.left) * strip.scale;
    const float right = place.right - (strip.source.right - strip.right_start) * strip.scale;
    const auto part = [&](const Range& across, const Range& source) {
        return ImagePart{.image = strip.image,
            .place = {across.first, place.top, across.last, place.bottom},
            .source = Box{source.first, strip.source.top, source.last, strip.source.bottom},
            .paint = strip.paint};
    };
    return {part({place.left, left}, {strip.source.left, strip.left_end}), part({left, right}, strip.middle),
        part({right, place.right}, {strip.right_start, strip.source.right})};
}

void append(ImageParts& parts, const ImageParts& more)
{
    parts.insert(parts.end(), more.begin(), more.end());
}

}
