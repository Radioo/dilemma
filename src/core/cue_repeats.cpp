#include "core/cue_repeats.h"

namespace dilemma {

namespace {

constexpr std::uint64_t updates_per_stock_frame = 2;

}

bool CueRepeats::repeated(std::uintptr_t cue, int clip, std::int32_t frame, std::uint64_t update)
{
    Seen& seen = m_seen[{cue, clip}];
    if (seen.update != update) {
        if (seen.update + 1 != update || seen.frame != frame) {
            seen.shown_since = update;
        }
        seen.repeat = (update - seen.shown_since) % updates_per_stock_frame != 0;
        seen.update = update;
        seen.frame = frame;
    }
    return seen.repeat;
}

}
