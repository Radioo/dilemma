#include "sub_screen/layer.h"

#include "sub_screen/screen_rate.h"

namespace dilemma::sub_screen {

namespace {

constexpr int fade_updates = updates_per_second / 6;

}

void Layer::open()
{
    if (wanted()) {
        return;
    }
    m_clip.go_to_deep(0);
    m_clip.play_deep();
    m_clip.go_to_and_play("in");
    m_phase = Phase::opening;
    m_updates = 0;
    if (m_entrance == Entrance::faded) {
        fade();
    }
}

void Layer::close()
{
    if (!wanted()) {
        return;
    }
    m_clip.go_to_and_play("out");
    m_phase = Phase::closing;
    m_updates = 0;
}

bool Layer::finished(std::string_view last_label) const
{
    switch (m_entrance) {
    case Entrance::played:
        return m_clip.frame() >= m_clip.label_frame(last_label).value_or(0);
    case Entrance::faded:
        return m_updates >= fade_updates;
    case Entrance::at_once:
        break;
    }
    return true;
}

void Layer::fade()
{
    const float part = static_cast<float>(m_updates) / static_cast<float>(fade_updates);
    m_clip.set_color({1.0F, 1.0F, 1.0F, m_phase == Phase::closing ? 1.0F - part : part});
}

void Layer::update()
{
    if (m_phase == Phase::closed) {
        return;
    }
    m_clip.advance();
    if (m_phase == Phase::ready) {
        return;
    }
    ++m_updates;
    if (m_entrance == Entrance::faded) {
        fade();
    }
    if (m_phase == Phase::opening && finished("in_end")) {
        m_phase = Phase::ready;
    } else if (m_phase == Phase::closing && finished("out_end")) {
        m_phase = Phase::closed;
    }
}

void Layer::draw(DrawList& list) const
{
    if (m_phase != Phase::closed) {
        m_clip.draw(list);
    }
}

}
