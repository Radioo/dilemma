#pragma once

#include "sub_screen/picture.h"

namespace dilemma::sub_screen {

struct Range {
    float first = 0.0F;
    float last = 0.0F;
};

struct Strip {
    const char* image = nullptr;
    Box source;
    float left_end = 0.0F;
    Range middle;
    float right_start = 0.0F;
    float scale = 1.0F;
    Paint paint = Paint::plain;
};

[[nodiscard]] ImageParts strip(const Strip& strip, const Box& place);
void append(ImageParts& parts, const ImageParts& more);

}
