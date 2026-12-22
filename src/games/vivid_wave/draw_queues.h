#pragma once

namespace dilemma::vivid_wave::draw_queues {

[[nodiscard]] bool install();
void mark_before_draws();
void frame_displayed();
void rewind_to_mark();
void clear_text();

}
