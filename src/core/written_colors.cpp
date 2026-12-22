#include "core/written_colors.h"

namespace dilemma {

void WrittenColors::start_frame()
{
    m_writes.clear();
    m_phase = Phase::moving;
}

void WrittenColors::start_drawing()
{
    m_phase = Phase::drawing;
}

void WrittenColors::start_second_update()
{
    m_phase = Phase::second_update;
}

void WrittenColors::written(std::uint32_t clip, const PlacedColor& before, ColorWrite kind)
{
    Write& write = m_writes[clip];
    if (m_phase != Phase::drawing) {
        write = {.held_when_measured = true};
    } else if (!write.before_drawing) {
        write.before_drawing = before;
    }
    write.tint = kind == ColorWrite::tint;
}

WrittenColors::Choice WrittenColors::choose(std::uint32_t clip, PoseUse use) const
{
    const auto found = m_writes.find(clip);
    if (found == m_writes.end()) {
        return {};
    }
    const Write& write = found->second;
    if (use == PoseUse::shown_on_screen) {
        return {.held = true, .opacity_follows = write.tint};
    }
    return {.from = write.before_drawing,
        .held = write.held_when_measured,
        .opacity_follows = write.held_when_measured && write.tint};
}

}
