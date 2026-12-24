#include "sub_screen/list_scroll.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace dilemma::sub_screen {

namespace {

constexpr std::size_t speeds_remembered = 5;
constexpr double fling_power = 1.1F;
constexpr int smallest_tab = 30;
constexpr int tab_room = 3000;
constexpr float frames_per_tab_pixel = 0.0013986015F;

int slowed(int speed)
{
    if (speed == 0) {
        return 0;
    }
    return speed > 0 ? speed - 1 : speed + 1;
}

}

void ListScroll::reset()
{
    *this = {};
}

void ListScroll::fling()
{
    if (m_recent_speeds.empty()) {
        return;
    }
    const auto [slowest, fastest] = std::ranges::minmax(m_recent_speeds);
    const int speed = m_speed >= 0 ? fastest : slowest;
    const auto faster = static_cast<int>(std::pow(std::abs(speed), fling_power));
    m_speed = speed >= 0 ? faster : -faster;
}

void ListScroll::update(const ListFinger& finger, int last_position)
{
    if (finger.touch == Touch::began) {
        m_speed = 0;
        m_recent_speeds.clear();
    }
    if (finger.touch == Touch::inside || finger.touch == Touch::outside) {
        m_speed = -finger.moved_down;
    } else {
        if (finger.touch == Touch::released || finger.touch == Touch::dropped) {
            fling();
        }
        m_speed = slowed(m_speed);
    }
    m_recent_speeds.push_back(m_speed);
    if (m_recent_speeds.size() > speeds_remembered) {
        m_recent_speeds.pop_front();
    }
    m_position = std::clamp(m_position + m_speed, 0, std::max(last_position, 0));
}

void ListScroll::put(int position)
{
    m_position = position;
    m_speed = 0;
    m_recent_speeds.clear();
}

int bar_tab_height(int rows)
{
    return std::max(smallest_tab, tab_room / rows);
}

BarFrames bar_frames(float ratio, int tab_height, int last_frame)
{
    const auto last = static_cast<float>(last_frame);
    const float tab = last * static_cast<float>(tab_height - smallest_tab) * frames_per_tab_pixel;
    return {.bar = static_cast<int>((last - tab) * ratio), .tab = static_cast<int>(tab)};
}

}
