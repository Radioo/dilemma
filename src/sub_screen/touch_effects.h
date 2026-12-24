#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/movie_clip.h"
#include "sub_screen/touch_area.h"

#include <cstddef>
#include <list>

namespace dilemma::sub_screen {

class TouchEffects {
public:
    explicit TouchEffects(const Animation& animation) : m_animation(&animation) {}

    void restart(bool enabled);
    void update(Contacts contacts);
    void draw(DrawList& list) const;

private:
    struct Effect {
        explicit Effect(const Animation& animation, const Point& at) : clip(animation), at(at) {}

        MovieClip clip;
        Point at;
    };

    void add(const Point& at);

    const Animation* m_animation;
    std::list<Effect> m_effects;
    bool m_enabled = true;
};

}
