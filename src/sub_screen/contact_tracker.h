#pragma once

#include "sub_screen/touch_area.h"
#include "sub_screen/touch_event.h"

#include <cstdint>
#include <vector>

namespace dilemma::sub_screen {

class ContactTracker {
public:
    void down(std::uint32_t pointer, const Point& at);
    void move(std::uint32_t pointer, const Point& at);
    void up(std::uint32_t pointer);
    void follow(const TouchEvents& events);

    [[nodiscard]] std::vector<Contact> take();

private:
    struct Tracked {
        std::uint32_t pointer = 0;
        Contact contact;
        bool lifted = false;
    };

    [[nodiscard]] Tracked* find(std::uint32_t pointer);

    std::vector<Tracked> m_tracked;
    std::uint32_t m_last_id = 0;
};

}
