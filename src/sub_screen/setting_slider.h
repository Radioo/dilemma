#pragma once

#include "sub_screen/request.h"
#include "sub_screen/settings.h"
#include "sub_screen/touch_button.h"

#include <optional>
#include <string>

namespace dilemma::sub_screen {

struct SliderPlan {
    Setting setting{};
    const char* group;
    const char* slider;
    const char* raise;
    const char* lower;
    const char* number;
};

struct SliderMove {
    int value = 0;
    bool dragged = false;
};

class SettingSlider {
public:
    explicit SettingSlider(const SliderPlan& plan);

    void start(MovieClip& page);
    [[nodiscard]] std::optional<SliderMove> update(MovieClip& page, Contacts contacts, const SettingState& state);

    [[nodiscard]] const SliderPlan& plan() const { return m_plan; }
    [[nodiscard]] std::string number_path() const { return m_number; }

private:
    void show(MovieClip& page, const SettingState& state) const;
    [[nodiscard]] int touched_value(MovieClip& page, Contacts contacts, const SettingState& state);

    SliderPlan m_plan;
    std::string m_slider;
    std::string m_number;
    TouchArea m_area;
    TouchButton m_raise;
    TouchButton m_lower;
};

}
