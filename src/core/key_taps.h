#pragma once

#include <cstdint>
#include <deque>

namespace dilemma {

class KeyTaps {
public:
    void tap(int key);

    [[nodiscard]] std::uint32_t held_on_next_poll();

private:
    std::deque<int> m_keys;
    int m_polls = 0;
};

}
