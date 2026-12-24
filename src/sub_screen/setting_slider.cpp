#include "sub_screen/setting_slider.h"

#include <algorithm>
#include <format>

namespace dilemma::sub_screen {

namespace {

constexpr int unused_end = 32;
constexpr float unavailable_brightness = 0.5F;

int value_at(const Box& box, float y, const SettingState& state)
{
    const int bottom = static_cast<int>(box.bottom) - unused_end;
    const int height = bottom - (static_cast<int>(box.top) + unused_end);
    if (height == 0) {
        return state.least;
    }
    const int above = (state.most - state.least) * (bottom - static_cast<int>(y)) / height;
    return std::clamp(state.least + above, state.least, state.most);
}

}

SettingSlider::SettingSlider(const SliderPlan& plan)
    : m_plan(plan), m_slider(std::format("{}/{}", plan.group, plan.slider)),
      m_number(std::format("{}/{}", plan.group, plan.number)), m_raise(std::format("{}/{}", plan.group, plan.raise)),
      m_lower(std::format("{}/{}", plan.group, plan.lower))
{
}

void SettingSlider::start(MovieClip& page)
{
    m_area.reset();
    m_raise.reset();
    m_lower.reset();
    for (const std::string& path : {m_slider + "/opsion_slider_fixbar_usr", m_number}) {
        if (MovieClip* unused = page.find(path)) {
            unused->show(false);
        }
    }
}

void SettingSlider::show(MovieClip& page, const SettingState& state) const
{
    if (MovieClip* group = page.find(m_plan.group)) {
        const float brightness = state.available ? 1.0F : unavailable_brightness;
        group->set_color({brightness, brightness, brightness, 1.0F});
    }
    MovieClip* bar = page.find(m_slider + "/option_slider_bar_usr");
    if (bar == nullptr || state.most == state.least) {
        return;
    }
    const int first = bar->label_frame("min").value_or(0);
    const int last = bar->label_frame("max").value_or(0);
    bar->go_to(first + (last - first) * (state.value - state.least) / (state.most - state.least));
    bar->stop();
}

int SettingSlider::touched_value(MovieClip& page, Contacts contacts, const SettingState& state)
{
    const MovieClip* slider = page.find(m_slider);
    const std::optional<Box> shape = touch_box(slider == nullptr ? std::nullopt : slider->world_bounds());
    m_area.update(shape, contacts);
    m_raise.update(page, contacts);
    m_lower.update(page, contacts);
    if (shape && m_area.touch() != Touch::none) {
        return value_at(*shape, m_area.at().y, state);
    }
    if (m_raise.clicked() || m_raise.repeats()) {
        return std::min(state.value + 1, state.most);
    }
    if (m_lower.clicked() || m_lower.repeats()) {
        return std::max(state.value - 1, state.least);
    }
    return state.value;
}

std::optional<SliderMove> SettingSlider::update(MovieClip& page, Contacts contacts, const SettingState& state)
{
    SettingState moved = state;
    moved.value = touched_value(page, state.available ? contacts : Contacts{}, state);
    show(page, moved);
    if (moved.value == state.value) {
        return std::nullopt;
    }
    return SliderMove{.value = moved.value, .dragged = m_area.touch() != Touch::none};
}

}
