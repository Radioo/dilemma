#include "sub_screen/touch_button.h"

#include "sub_screen/screen_rate.h"

namespace dilemma::sub_screen {

namespace {

constexpr int first_repeat = updates_per_second / 2;
constexpr int repeat_interval = updates_per_second / 20;

}

void TouchButton::update(MovieClip& layer, Contacts contacts)
{
    MovieClip* clip = layer.find(m_path);
    if (clip == nullptr) {
        m_area.reset();
        return;
    }
    m_area.update(touch_box(clip->world_bounds()), contacts);
    if (m_lit_when_held) {
        light(*clip);
    }
}

void TouchButton::light(MovieClip& clip) const
{
    const Touch before = m_area.previous();
    const Touch now = m_area.touch();
    const bool entered = now == Touch::began || (now == Touch::inside && before == Touch::outside);
    const bool left = now == Touch::outside && before != Touch::outside;
    if (entered) {
        clip.go_to_and_play("press");
    } else if (left || now == Touch::released || now == Touch::dropped) {
        clip.go_to_and_play("release");
    }
}

void TouchButton::let_go(MovieClip& layer)
{
    MovieClip* clip = layer.find(m_path);
    if (clip != nullptr && m_area.held() && m_lit_when_held) {
        clip->go_to_and_play("release");
    }
    m_area.reset();
}

bool TouchButton::repeats() const
{
    const int held = m_area.updates_held();
    return m_area.touch() == Touch::inside && held >= first_repeat && held % repeat_interval == 0;
}

}
