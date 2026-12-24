#pragma once

#include "sub_screen/request.h"

#include <array>

namespace dilemma::sub_screen {

struct SettingState {
    int value = 0;
    int least = 0;
    int most = 0;
    bool available = true;

    bool operator==(const SettingState&) const = default;
};

class Settings {
public:
    [[nodiscard]] SettingState& operator[](Setting setting) { return m_states[static_cast<std::size_t>(setting)]; }
    [[nodiscard]] const SettingState& operator[](Setting setting) const
    {
        return m_states[static_cast<std::size_t>(setting)];
    }

    bool operator==(const Settings&) const = default;

private:
    std::array<SettingState, setting_count> m_states{};
};

}
