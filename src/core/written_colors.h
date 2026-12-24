#pragma once

#include "core/afp_pose.h"

#include <ankerl/unordered_dense.h>

#include <cstdint>
#include <optional>

namespace dilemma {

enum class PoseUse : std::uint8_t {
    measured_by_game,
    shown_on_screen,
};

enum class ColorWrite : std::uint8_t {
    whole,
    tint,
};

class WrittenColors {
public:
    using PlacedColor = std::optional<afp_pose::ColorTransform>;

    struct Choice {
        std::optional<PlacedColor> from;
        bool held = false;
        bool opacity_follows = false;
    };

    void start_frame();
    void start_drawing();
    void start_second_update();
    void written(std::uint32_t clip, const PlacedColor& before, ColorWrite kind = ColorWrite::whole);
    [[nodiscard]] Choice choose(std::uint32_t clip, PoseUse use) const;

private:
    enum class Phase : std::uint8_t {
        moving,
        drawing,
        second_update,
    };

    struct Write {
        bool held_when_measured = false;
        bool tint = false;
        std::optional<PlacedColor> before_drawing;
    };

    Phase m_phase = Phase::moving;
    ankerl::unordered_dense::map<std::uint32_t, Write> m_writes;
};

}
