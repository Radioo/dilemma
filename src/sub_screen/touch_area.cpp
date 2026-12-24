#include "sub_screen/touch_area.h"

#include "core/units.h"

#include <algorithm>
#include <cmath>

namespace dilemma::sub_screen {

namespace {

float rounded(float value)
{
    return std::floor(value + units::half);
}

const Contact* contact_of(Contacts contacts, std::optional<std::uint32_t> id)
{
    const auto found = std::ranges::find_if(contacts, [&](const Contact& contact) { return contact.id == id; });
    return found == contacts.end() ? nullptr : &*found;
}

}

bool contains(const std::optional<Box>& area, const Point& point)
{
    return area && point.x >= area->left && point.x < area->right && point.y >= area->top && point.y < area->bottom;
}

std::optional<Box> touch_box(const std::optional<Box>& bounds)
{
    if (!bounds) {
        return std::nullopt;
    }
    const float left = rounded(bounds->left);
    const float top = rounded(bounds->top);
    return Box{.left = left,
        .top = top,
        .right = left + rounded(bounds->right - bounds->left),
        .bottom = top + rounded(bounds->bottom - bounds->top)};
}

bool TouchArea::held() const
{
    return m_touch == Touch::began || m_touch == Touch::inside || m_touch == Touch::outside;
}

void TouchArea::reset()
{
    *this = {};
}

void TouchArea::update(const std::optional<Box>& area, Contacts contacts)
{
    follow(area, contacts);
    const Contact* contact = contact_of(contacts, m_contact);
    m_previous = m_touch;
    m_touch = next_touch(area, contact);
    if (contact != nullptr) {
        m_previous_at = m_touch == Touch::began ? contact->at : m_at;
        m_at = contact->at;
    }
    if (m_touch == Touch::began) {
        m_started_at = m_at;
    }
    if (m_touch == Touch::none) {
        m_contact.reset();
    }
    m_updates_held = m_touch == Touch::none || m_touch == Touch::began ? 0 : m_updates_held + 1;
}

void TouchArea::follow(const std::optional<Box>& area, Contacts contacts)
{
    if (contact_of(contacts, m_contact) != nullptr) {
        return;
    }
    m_contact.reset();
    for (const Contact& contact : contacts) {
        if (contact.began && contact.down && contains(area, contact.at)) {
            m_contact = contact.id;
            return;
        }
    }
}

Touch TouchArea::next_touch(const std::optional<Box>& area, const Contact* contact) const
{
    if (!held()) {
        return contact != nullptr && contact->began && contact->down ? Touch::began : Touch::none;
    }
    const bool inside = contact != nullptr && contains(area, contact->at);
    if (contact != nullptr && contact->down) {
        return inside ? Touch::inside : Touch::outside;
    }
    return inside ? Touch::released : Touch::dropped;
}

}
