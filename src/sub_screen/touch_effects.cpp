#include "sub_screen/touch_effects.h"

namespace dilemma::sub_screen {

namespace {

constexpr std::size_t most_effects = 20;

void move(Quad& quad, const Point& by)
{
    for (ShapePoint& corner : quad.corners) {
        corner.x += by.x;
        corner.y += by.y;
    }
}

}

void TouchEffects::restart(bool enabled)
{
    m_effects.clear();
    m_enabled = enabled;
}

void TouchEffects::add(const Point& at)
{
    if (m_effects.size() == most_effects) {
        m_effects.pop_front();
    }
    const Point& middle = m_animation->movie.middle;
    m_effects.emplace_back(*m_animation, Point{.x = at.x - middle.x, .y = at.y - middle.y}).clip.go_to_and_play("in");
}

void TouchEffects::update(Contacts contacts)
{
    for (Effect& effect : m_effects) {
        effect.clip.advance();
    }
    std::erase_if(m_effects,
        [](const Effect& effect) { return effect.clip.frame() >= effect.clip.label_frame("in_end").value_or(0); });
    if (!m_enabled) {
        return;
    }
    for (const Contact& contact : contacts) {
        if (contact.down && contact.began) {
            add(contact.at);
        }
    }
}

void TouchEffects::draw(DrawList& list) const
{
    for (const Effect& effect : m_effects) {
        const std::size_t first = list.size();
        effect.clip.draw(list);
        for (std::size_t index = first; index < list.size(); ++index) {
            move(list[index], effect.at);
        }
    }
}

}
