#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::vivid_wave::song_layout {

namespace play {

inline constexpr Field<std::uintptr_t> work{0x8};
inline constexpr Field<std::uintptr_t> hud{0x10};
inline constexpr Field<std::uintptr_t> background{0x18};
inline constexpr Field<std::uintptr_t> left_pad{0x28};
inline constexpr Field<std::uintptr_t> right_pad{0x30};
inline constexpr Field<std::uintptr_t> buttons{0x38};
inline constexpr Field<std::uintptr_t> lasers{0x48};
inline constexpr Field<std::uintptr_t> notes{0x58};
inline constexpr Field<std::uintptr_t> chart{0x60};
inline constexpr Field<std::int32_t> updates{0x23C};

}

namespace work {

inline constexpr Field<double> hi_speed{0x1E8};
inline constexpr Field<std::uint8_t> playing{0x1F0};
inline constexpr Field<std::int32_t> judgement{0x1F8};
inline constexpr Field<std::int32_t> judged_kind{0x1FC};
inline constexpr Field<std::int32_t> previous_tick{0x200};
inline constexpr Field<std::int32_t> tick{0x204};
inline constexpr Field<std::int64_t> turned_angle{0x2B0};
inline constexpr std::uintptr_t tilt = 0x2F0;

}

namespace hud {

inline constexpr Field<std::int32_t> picture_offset{0x954};
inline constexpr Field<std::int32_t> sound_offset{0x98C};

}

namespace buttons {

inline constexpr Field<std::uint32_t> pressed{0x10};
inline constexpr Field<std::uint32_t> released{0x14};
inline constexpr Field<std::uint32_t> held{0x18};

}

namespace knob {

inline constexpr Field<std::int32_t> position{0x20};

}

namespace lasers {

inline constexpr std::uintptr_t lanes = 0x28;
inline constexpr std::uintptr_t lane_stride = 0x58;
inline constexpr Field<std::int32_t> follow_grace{0x2C};
inline constexpr Field<std::int32_t> line_position{0x3C};
inline constexpr Field<std::uint8_t> left_line_active{0x44};
inline constexpr Field<std::int32_t> followed_start_tick{0x58};
inline constexpr Field<std::uint8_t> right_line_active{0x9C};
inline constexpr std::uintptr_t sections = 0x8C0;
inline constexpr std::uintptr_t section_stride = 0x68;
inline constexpr std::uintptr_t section_count = 256;
inline constexpr Field<double> pixels_per_step{0x70D8};
inline constexpr std::uintptr_t scroll_state = 0x70E0;
inline constexpr Field<double> scroll{0x70E8};
inline constexpr Field<std::int32_t> tilt{0x7138};

}

namespace section {

inline constexpr Field<std::int32_t> lane{0x0};
inline constexpr Field<std::int32_t> start_tick{0x8};
inline constexpr Field<double> place{0x10};
inline constexpr Field<std::uint16_t> end_position{0x18};
inline constexpr Field<std::int32_t> length{0x1C};
inline constexpr Field<double> scroll_length{0x20};
inline constexpr Field<std::uint16_t> start_position{0x28};
inline constexpr Field<std::int32_t> slam_result{0x34};
inline constexpr Field<std::uint16_t> kind{0x3A};

}

namespace notes {

inline constexpr std::uintptr_t button_notes = 0x60;
inline constexpr std::uintptr_t held_note_draws = 0x4B90;
inline constexpr Field<double> pixels_per_step{0x6A18};
inline constexpr Field<double> scroll{0x6A28};
inline constexpr Field<std::int32_t> tick{0x818C};
inline constexpr Field<std::uint8_t> chain_tick{0x819C};

}

namespace note {

inline constexpr Field<double> place{0x8};

}

namespace background {

inline constexpr Field<float> scroll{0x1C0};
inline constexpr Field<float> scroll_step{0x1C4};
inline constexpr Field<float> scroll_rate{0x1C8};

}

}
