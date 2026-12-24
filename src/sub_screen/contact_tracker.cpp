#include "sub_screen/contact_tracker.h"

#include <algorithm>

namespace dilemma::sub_screen {

ContactTracker::Tracked* ContactTracker::find(std::uint32_t pointer)
{
    const auto found = std::ranges::find_if(
        m_tracked, [&](const Tracked& tracked) { return tracked.pointer == pointer && !tracked.lifted; });
    return found == m_tracked.end() ? nullptr : &*found;
}

void ContactTracker::down(std::uint32_t pointer, const Point& at)
{
    up(pointer);
    ++m_last_id;
    m_tracked.push_back({.pointer = pointer, .contact = {.id = m_last_id, .at = at, .began = true}});
}

void ContactTracker::move(std::uint32_t pointer, const Point& at)
{
    if (Tracked* tracked = find(pointer)) {
        tracked->contact.at = at;
    }
}

void ContactTracker::up(std::uint32_t pointer)
{
    if (Tracked* tracked = find(pointer)) {
        tracked->lifted = true;
    }
}

void ContactTracker::follow(const TouchEvents& events)
{
    for (const TouchEvent& event : events) {
        switch (event.step) {
        case TouchStep::down:
            down(event.pointer, event.at);
            break;
        case TouchStep::move:
            move(event.pointer, event.at);
            break;
        case TouchStep::up:
            up(event.pointer);
            break;
        }
    }
}

std::vector<Contact> ContactTracker::take()
{
    std::vector<Contact> contacts;
    for (Tracked& tracked : m_tracked) {
        Contact& contact = tracked.contact;
        contact.down = contact.began || !tracked.lifted;
        contacts.push_back(contact);
        contact.began = false;
    }
    std::erase_if(m_tracked, [](const Tracked& tracked) { return !tracked.contact.down; });
    return contacts;
}

}
