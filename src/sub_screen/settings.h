#pragma once

#include "sub_screen/request.h"

#include <array>
#include <cstdint>

namespace dilemma::sub_screen {

enum class OffsetUnit : std::uint8_t {
    millisecond,
    step
};

struct SettingState {
    int value = 0;
    int least = 0;
    int most = 0;
    bool available = true;
    OffsetUnit unit = OffsetUnit::millisecond;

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
