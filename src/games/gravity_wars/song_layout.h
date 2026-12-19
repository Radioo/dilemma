#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::gravity_wars::song_layout {

namespace play {

inline constexpr Field<std::uintptr_t> work{0x4};
inline constexpr Field<std::uintptr_t> hud{0x8};
inline constexpr Field<std::uintptr_t> background{0xC};
inline constexpr Field<std::uintptr_t> left_pad{0x14};
inline constexpr Field<std::uintptr_t> right_pad{0x18};
inline constexpr Field<std::uintptr_t> buttons{0x1C};
inline constexpr Field<std::uintptr_t> lasers{0x24};
inline constexpr Field<std::uintptr_t> notes{0x2C};

}

namespace work {

inline constexpr Field<std::uint8_t> playing{0x1B8};
inline constexpr Field<std::int32_t> judgement{0x1C0};
inline constexpr Field<std::int32_t> judged_kind{0x1C4};
inline constexpr Field<std::int32_t> previous_tick{0x1C8};
inline constexpr Field<std::int32_t> tick{0x1CC};
inline constexpr std::uintptr_t tilt = 0x270;

}

namespace buttons {

inline constexpr Field<std::uint32_t> pressed{0x8};
inline constexpr Field<std::uint32_t> released{0xC};
inline constexpr Field<std::uint32_t> held{0x10};

}

namespace knob {

inline constexpr Field<std::int32_t> position{0x18};

}

namespace notes {

inline constexpr Field<std::int32_t> tick{0x6CE4};
inline constexpr Field<std::uint8_t> chain_tick{0x6CF4};

}

namespace lasers {

inline constexpr std::uintptr_t lanes = 0x18;
inline constexpr std::uintptr_t lane_stride = 0x50;
inline constexpr Field<std::int32_t> follow_grace{0x1C};
inline constexpr Field<std::uint8_t> left_line_active{0x2C};
inline constexpr Field<std::uint8_t> right_line_active{0x7C};
inline constexpr std::uintptr_t sections = 0x540;
inline constexpr std::uintptr_t section_stride = 0x58;
inline constexpr int section_count = 128;
inline constexpr std::uintptr_t scroll_state = 0x3160;
inline constexpr Field<std::int32_t> tilt{0x31A0};

}

namespace section {

inline constexpr Field<std::int32_t> lane{0x0};
inline constexpr Field<std::int32_t> start_tick{0x8};
inline constexpr Field<std::uint16_t> end_position{0x18};
inline constexpr Field<std::int32_t> length{0x1C};
inline constexpr Field<std::uint16_t> start_position{0x28};
inline constexpr Field<std::uint16_t> kind{0x3A};

}

namespace background {

inline constexpr Field<float> scroll{0x1A0};
inline constexpr Field<float> scroll_step{0x1A4};
inline constexpr Field<float> scroll_rate{0x1A8};

}

}
