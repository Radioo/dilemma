#pragma once

namespace dilemma::fast_slow_indicator {

struct Placement {
    const char* anchor_clip;
    float centre_x;
    float text_top;
    float letter_pitch;
    float letter_top;
};

void update(int afp_layer, const Placement& placement);

}
