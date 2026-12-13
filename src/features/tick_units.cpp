#include "features/tick_units.h"

#include "core/memory.h"

#include <array>

namespace dilemma::tick_units {

namespace {

constexpr std::int64_t micros_per_tick = 1000000;

namespace note {
constexpr Field<std::int32_t> tick{0x00};
constexpr Field<std::uint16_t> length{0x06};
}

namespace laser_segment {
constexpr Field<std::int32_t> start{0x00};
constexpr Field<std::uint16_t> length{0x12};
}

namespace event {
constexpr Field<std::int32_t> tick{0x00};
}

namespace bpm_segment {
constexpr std::uintptr_t stride = 0x40;
constexpr Field<std::int32_t> start_tick{0x14};
constexpr Field<std::int32_t> start_micros{0x18};
}

namespace cNoteData {
constexpr std::array note_lanes{
    Records{{0x00}, {0x10}, 0x20},
    Records{{0x04}, {0x14}, 0x20},
    Records{{0x08}, {0x18}, 0x20},
    Records{{0x0C}, {0x1C}, 0x20},
    Records{{0x20}, {0x28}, 0x20},
    Records{{0x24}, {0x2C}, 0x20},
};
constexpr std::array laser_lanes{Records{{0x30}, {0x38}, 0x30}, Records{{0x34}, {0x3C}, 0x30}};
constexpr Records events{{0x40}, {0x44}, 0x20};
constexpr std::uintptr_t bpm_segments = 0x48;
constexpr Field<std::int32_t> bpm_segment_count{0x2048};
constexpr Field<std::int32_t> end_marker_tick{0x2070};
constexpr Field<std::int32_t> latest_note_end_tick{0x2074};
}

void double_bpm_segment(std::uintptr_t segment)
{
    const std::int64_t micros = static_cast<std::int64_t>(bpm_segment::start_tick.get(segment)) * micros_per_tick
        + bpm_segment::start_micros.get(segment);
    const std::int64_t doubled = micros * 2;
    bpm_segment::start_tick.set(segment, static_cast<std::int32_t>(doubled / micros_per_tick));
    bpm_segment::start_micros.set(segment, static_cast<std::int32_t>(doubled % micros_per_tick));
}

}

std::uint32_t doubled_register(std::uint32_t ticks)
{
    return static_cast<std::uint32_t>(doubled(static_cast<std::int32_t>(ticks)));
}

std::uint32_t stock_ticks_register(std::uint32_t ticks)
{
    return static_cast<std::uint32_t>(stock_ticks(static_cast<std::int32_t>(ticks)));
}

std::uint32_t stock_ticks_after_subtracting(std::uint32_t value, std::int32_t subtrahend)
{
    const std::int32_t difference = static_cast<std::int32_t>(value) - subtrahend;
    return static_cast<std::uint32_t>(stock_ticks(difference) + subtrahend);
}

void double_chart(std::uintptr_t chart)
{
    for (const Records& lane : cNoteData::note_lanes) {
        lane.for_each(chart, [](std::uintptr_t note) {
            note::tick.set(note, doubled(note::tick.get(note)));
            note::length.set(note, static_cast<std::uint16_t>(note::length.get(note) * 2));
        });
    }
    for (const Records& lane : cNoteData::laser_lanes) {
        lane.for_each(chart, [](std::uintptr_t segment) {
            laser_segment::start.set(segment, doubled(laser_segment::start.get(segment)));
            laser_segment::length.set(segment, static_cast<std::uint16_t>(laser_segment::length.get(segment) * 2));
        });
    }
    cNoteData::events.for_each(
        chart, [](std::uintptr_t event) { event::tick.set(event, doubled(event::tick.get(event))); });
    const std::int32_t segments = cNoteData::bpm_segment_count.get(chart);
    for (std::int32_t i = 0; i < segments; ++i) {
        double_bpm_segment(chart + cNoteData::bpm_segments + static_cast<std::uintptr_t>(i) * bpm_segment::stride);
    }
    cNoteData::end_marker_tick.set(chart, doubled(cNoteData::end_marker_tick.get(chart)));
    cNoteData::latest_note_end_tick.set(chart, doubled(cNoteData::latest_note_end_tick.get(chart)));
}

}
