#pragma once

#include "sub_screen/touch_area.h"

#include <deque>

namespace dilemma::sub_screen {

struct ListFinger {
    Touch touch = Touch::none;
    int moved_down = 0;
};

class ListScroll {
public:
    void reset();
    void update(const ListFinger& finger, int last_position);
    void put(int position);

    [[nodiscard]] int position() const { return m_position; }

private:
    void fling();

    int m_position = 0;
    int m_speed = 0;
    std::deque<int> m_recent_speeds;
};

[[nodiscard]] int bar_tab_height(int rows);

struct BarFrames {
    int bar = 0;
    int tab = 0;
};

[[nodiscard]] BarFrames bar_frames(float ratio, int tab_height, int last_frame);

}
