#pragma once

namespace dilemma::gravity_wars::map_picture {

[[nodiscard]] bool install();
void start_frame();
void redraw_half_a_frame_ahead();
void restore_frame();

}
