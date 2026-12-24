#pragma once

#include "sub_screen/movie_clip.h"
#include "sub_screen/touch_area.h"

#include <string>
#include <utility>

namespace dilemma::sub_screen {

class TouchButton {
public:
    explicit TouchButton(std::string path) : m_path(std::move(path)) {}

    void update(MovieClip& layer, Contacts contacts);
    void reset() { m_area.reset(); }
    void let_go(MovieClip& layer);
    void set_lit_when_held(bool lit) { m_lit_when_held = lit; }

    [[nodiscard]] bool pressed() const { return m_area.touch() == Touch::began; }
    [[nodiscard]] bool clicked() const { return m_area.touch() == Touch::released; }
    [[nodiscard]] bool repeats() const;
    [[nodiscard]] bool held() const { return m_area.held(); }
    [[nodiscard]] Point at() const { return m_area.at(); }
    [[nodiscard]] const std::string& path() const { return m_path; }

private:
    void light(MovieClip& clip) const;

    std::string m_path;
    bool m_lit_when_held = true;
    TouchArea m_area;
};

}
