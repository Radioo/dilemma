#pragma once

#include "core/memory.h"
#include "games/gravity_wars/edition.h"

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
inline constexpr Field<std::uintptr_t> chart{0x30};

}

namespace work {

inline constexpr Field<std::uint8_t> playing{0x1B8};
inline constexpr Field<std::int32_t> judgement{0x1C0};
inline constexpr Field<std::int32_t> judged_kind{0x1C4};
inline constexpr Field<std::int32_t> previous_tick{0x1C8};
inline constexpr Field<std::int32_t> tick{0x1CC};
inline constexpr PerEdition<std::uintptr_t> tilt{.gravity_wars = 0x270, .heavenly_haven = 0x278};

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

inline constexpr std::uintptr_t chip_sprites = 0x4460;
inline constexpr std::uintptr_t hold_draws = 0x4B58;
inline constexpr PerEdition<Field<double>> pixels_per_step{.gravity_wars{0x68B0}, .heavenly_haven{0x68E0}};
inline constexpr PerEdition<Field<double>> scroll{.gravity_wars{0x68C0}, .heavenly_haven{0x68F0}};
inline constexpr PerEdition<Field<std::int32_t>> tick{.gravity_wars{0x6CE4}, .heavenly_haven{0x6D14}};
inline constexpr PerEdition<Field<std::uint8_t>> chain_tick{.gravity_wars{0x6CF4}, .heavenly_haven{0x6D24}};

}

namespace note {

inline constexpr Field<double> place{0x8};

}

namespace fx_hold {

inline constexpr Field<std::int32_t> first_sprite{0x2C};

}

namespace lasers {

inline constexpr std::uintptr_t lanes = 0x18;
inline constexpr PerEdition<std::uintptr_t> lane_stride{.gravity_wars = 0x50, .heavenly_haven = 0x58};
inline constexpr Field<std::int32_t> follow_grace{0x1C};
inline constexpr PerEdition<Field<std::uint8_t>> left_line_active{.gravity_wars{0x2C}, .heavenly_haven{0x34}};
inline constexpr PerEdition<Field<std::int32_t>> line_position{.gravity_wars{0x28}, .heavenly_haven{0x2C}};
inline constexpr PerEdition<Field<std::int32_t>> followed_start_tick{.gravity_wars{0x40}, .heavenly_haven{0x48}};
inline constexpr PerEdition<Field<std::uint8_t>> right_line_active{.gravity_wars{0x7C}, .heavenly_haven{0x8C}};
inline constexpr PerEdition<std::uintptr_t> sections{.gravity_wars = 0x540, .heavenly_haven = 0x550};
inline constexpr std::uintptr_t section_stride = 0x58;
inline constexpr PerEdition<std::uintptr_t> section_count{.gravity_wars = 128, .heavenly_haven = 165};
inline constexpr PerEdition<std::uintptr_t> scroll_state{.gravity_wars = 0x3160, .heavenly_haven = 0x3E28};
inline constexpr PerEdition<Field<double>> pixels_per_step{.gravity_wars{0x3158}, .heavenly_haven{0x3E20}};
inline constexpr PerEdition<Field<double>> scroll{.gravity_wars{0x3168}, .heavenly_haven{0x3E30}};
inline constexpr PerEdition<Field<std::int32_t>> tilt{.gravity_wars{0x31A0}, .heavenly_haven{0x3E68}};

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

namespace background {

inline constexpr Field<float> scroll{0x1A0};
inline constexpr Field<float> scroll_step{0x1A4};
inline constexpr Field<float> scroll_rate{0x1A8};

}

}
