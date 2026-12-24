#include "core/key_taps.h"

#include <array>
#include <cstddef>

namespace dilemma {

namespace {

constexpr std::array<std::uint32_t, 12> key_bits{
    0x100, 0x200, 0x2000, 0x2, 0x400, 0x4000, 0x4, 0x800, 0x8000, 0x8, 0x1000, 0x1};
constexpr int held_polls = 2;
constexpr int polls_per_tap = held_polls * 2;

}

void KeyTaps::tap(int key)
{
    if (key >= 0 && static_cast<std::size_t>(key) < key_bits.size()) {
        m_keys.push_back(key);
    }
}

std::uint32_t KeyTaps::held_on_next_poll()
{
    if (m_keys.empty()) {
        return 0;
    }
    const std::uint32_t bit = key_bits[static_cast<std::size_t>(m_keys.front())];
    const bool held = m_polls < held_polls;
    ++m_polls;
    if (m_polls == polls_per_tap) {
        m_keys.pop_front();
        m_polls = 0;
    }
    return held ? bit : 0;
}

}
