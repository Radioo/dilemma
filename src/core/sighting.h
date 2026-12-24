#pragma once

namespace dilemma {

class Sighting {
public:
    void see() { m_updates_left = updates_remembered; }
    void count_update() { m_updates_left -= m_updates_left > 0 ? 1 : 0; }
    [[nodiscard]] bool recent() const { return m_updates_left > 0; }

private:
    static constexpr int updates_remembered = 4;

    int m_updates_left = 0;
};

}
