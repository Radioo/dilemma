#include "sub_screen/scroll_bar.h"

#include "core/units.h"
#include "sub_screen/list_scroll.h"

#include <algorithm>
#include <cmath>

namespace dilemma::sub_screen {

namespace {

constexpr const char* bar_path = "scroll_bar_usr";
constexpr const char* tab_path = "scroll_bar_usr/scroll_bar_tab_usr";
constexpr const char* last_frame_label = "max";
constexpr float track_height = 745.0F;

void stand_at(MovieClip* clip, int frame)
{
    if (clip != nullptr) {
        clip->go_to(frame);
        clip->stop();
    }
}

}

void ScrollBar::start(MovieClip& page)
{
    *this = {};
    if (MovieClip* bar = page.find(bar_path)) {
        bar->show(false);
    }
}

void ScrollBar::let_go()
{
    m_touch.reset();
    m_held = false;
}

void ScrollBar::set_ratio(float ratio)
{
    m_ratio = std::clamp(ratio, 0.0F, 1.0F);
}

Box ScrollBar::tab() const
{
    const float top = m_area.top + std::trunc((track_height - m_tab_height) * m_ratio);
    return {.left = m_area.left, .top = top, .right = m_area.right, .bottom = top + m_tab_height};
}

void ScrollBar::take_hold()
{
    const Point at = m_touch.at();
    if (!contains(tab(), at)) {
        set_ratio((at.y - m_tab_height * units::half - m_area.top) / (track_height - m_tab_height));
    }
    m_ratio_at_start = m_ratio;
    m_held = true;
}

void ScrollBar::drag()
{
    const float moved = m_touch.at().y - m_touch.started_at().y;
    set_ratio(m_ratio_at_start + moved / (track_height - m_tab_height));
    m_held = m_touch.held();
}

void ScrollBar::update(Contacts contacts)
{
    m_dragged = m_held;
    m_touch.update(m_active ? std::optional<Box>(m_area) : std::nullopt, contacts);
    if (m_dragged) {
        drag();
    } else if (m_touch.touch() == Touch::began) {
        take_hold();
    }
}

void ScrollBar::show(MovieClip& page, int rows, int rows_in_view)
{
    MovieClip* bar = page.find(bar_path);
    MovieClip* tab_clip = page.find(tab_path);
    m_active = rows > rows_in_view && bar != nullptr && tab_clip != nullptr;
    if (bar != nullptr) {
        bar->show(m_active);
    }
    if (!m_active) {
        return;
    }
    const Box bounds = bar->world_bounds().value_or(Box{});
    const float left = std::trunc(bounds.left);
    const float top = std::trunc(bounds.top);
    m_area = {.left = left,
        .top = top,
        .right = left + std::trunc(bounds.right - bounds.left) + 1.0F,
        .bottom = top + track_height + 1.0F};
    const int tab_height = bar_tab_height(rows);
    m_tab_height = static_cast<float>(tab_height);
    const BarFrames frames = bar_frames(m_ratio, tab_height, bar->label_frame(last_frame_label).value_or(0));
    stand_at(bar, frames.bar);
    stand_at(tab_clip, frames.tab);
}

}
