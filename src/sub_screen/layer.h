#pragma once

#include "sub_screen/movie_clip.h"

#include <string_view>

namespace dilemma::sub_screen {

enum class Entrance {
    played,
    faded,
    at_once
};

class Layer {
public:
    Layer(const Animation& animation, Entrance entrance) : m_clip(animation), m_entrance(entrance) {}

    void open();
    void close();
    void update();
    void draw(DrawList& list) const;

    [[nodiscard]] bool closed() const { return m_phase == Phase::closed; }
    [[nodiscard]] bool ready() const { return m_phase == Phase::ready; }
    [[nodiscard]] bool wanted() const { return m_phase == Phase::ready || m_phase == Phase::opening; }
    [[nodiscard]] MovieClip& clip() { return m_clip; }

private:
    enum class Phase {
        closed,
        opening,
        ready,
        closing
    };

    void fade();
    [[nodiscard]] bool finished(std::string_view last_label) const;

    MovieClip m_clip;
    Entrance m_entrance;
    Phase m_phase = Phase::closed;
    int m_updates = 0;
};

}
