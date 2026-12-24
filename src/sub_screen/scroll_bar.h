#pragma once

#include "sub_screen/movie_clip.h"
#include "sub_screen/touch_area.h"

namespace dilemma::sub_screen {

class ScrollBar {
public:
    void start(MovieClip& page);
    void update(Contacts contacts);
    void show(MovieClip& page, int rows, int rows_in_view);
    void let_go();
    void set_ratio(float ratio);

    [[nodiscard]] bool dragged() const { return m_dragged; }
    [[nodiscard]] float ratio() const { return m_ratio; }
    [[nodiscard]] Point finger() const { return m_touch.at(); }

private:
    [[nodiscard]] Box tab() const;
    void take_hold();
    void drag();

    TouchArea m_touch;
    Box m_area;
    float m_tab_height = 0.0F;
    float m_ratio = 0.0F;
    float m_ratio_at_start = 0.0F;
    bool m_active = false;
    bool m_held = false;
    bool m_dragged = false;
};

}
