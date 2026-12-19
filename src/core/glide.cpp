#include "core/glide.h"

#include <array>
#include <cmath>

namespace dilemma {

namespace {

constexpr std::size_t most_axes = 2;

struct Gap {
    std::array<double, most_axes> targets{};
    std::array<double, most_axes> axes{};
    double length = 0.0;
};

double target_of(const Glide& glide, std::uintptr_t object, std::uintptr_t axis_offset)
{
    const std::uintptr_t address = object + glide.target + axis_offset;
    switch (glide.target_kind) {
    case GlideTarget::whole:
        return read<std::int32_t>(address);
    case GlideTarget::real:
        return read<float>(address);
    case GlideTarget::rest:
        break;
    }
    return 0.0;
}

std::int32_t wheel_size(const Glide& glide, std::uintptr_t object)
{
    return glide.wheel_positions == 0 ? 0 : read<std::int32_t>(object + glide.wheel_positions);
}

Gap gap_of(const Glide& glide, std::uintptr_t object)
{
    const std::int32_t wheel = wheel_size(glide, object);
    Gap gap;
    for (std::size_t axis = 0; axis < glide.axes; ++axis) {
        const std::uintptr_t axis_offset = axis * sizeof(float);
        const double value = read<float>(object + glide.value + axis_offset);
        gap.targets[axis] = target_of(glide, object, axis_offset);
        gap.axes[axis] = wheel > 0 ? gap_round_wheel(gap.targets[axis], value, wheel) : gap.targets[axis] - value;
        gap.length = std::hypot(gap.length, gap.axes[axis]);
    }
    return gap;
}

double on_wheel(double position, std::int32_t wheel)
{
    if (wheel <= 0) {
        return position;
    }
    const double turned = std::fmod(position, wheel);
    return turned < 0.0 ? turned + wheel : turned;
}

void set_gap(const Glide& glide, std::uintptr_t object, const Gap& gap, double length)
{
    for (std::size_t axis = 0; axis < glide.axes; ++axis) {
        const double value = gap.targets[axis] - gap.axes[axis] * length / gap.length;
        write(object + glide.value + axis * sizeof(float),
            static_cast<float>(on_wheel(value, wheel_size(glide, object))));
    }
}

bool still_gliding(const Glide& glide, const Gap& gap)
{
    const bool stopped = glide.stops_at_negative_target && gap.targets[0] < 0.0;
    return !stopped && gap.length > 0.0 && gap_half_a_frame_after(glide.approach, gap.length) >= glide.settled;
}

}

bool glides(const Glide& glide, std::uintptr_t object)
{
    return still_gliding(glide, gap_of(glide, object));
}

void rewind_to_half_a_frame_ahead(const Glide& glide, std::uintptr_t object)
{
    const Gap gap = gap_of(glide, object);
    if (still_gliding(glide, gap)) {
        const double ahead = gap_half_a_frame_after(glide.approach, gap.length);
        set_gap(glide, object, gap, gap_a_frame_before(glide.approach, ahead));
    }
}

void rewind_to_half_a_frame_behind(const Glide& glide, std::uintptr_t object)
{
    const Gap gap = gap_of(glide, object);
    if (still_gliding(glide, gap)) {
        const double behind = gap_half_a_frame_before(glide.approach, gap.length);
        set_gap(glide, object, gap, gap_a_frame_before(glide.approach, behind));
    }
}

void rewind_a_frame(const Glide& glide, std::uintptr_t object)
{
    const Gap gap = gap_of(glide, object);
    if (still_gliding(glide, gap)) {
        set_gap(glide, object, gap, gap_a_frame_before(glide.approach, gap.length));
    }
}

void advance_half_a_frame(const Glide& glide, std::uintptr_t object)
{
    const Gap gap = gap_of(glide, object);
    if (still_gliding(glide, gap)) {
        set_gap(glide, object, gap, gap_half_a_frame_after(glide.approach, gap.length));
    }
}

}
