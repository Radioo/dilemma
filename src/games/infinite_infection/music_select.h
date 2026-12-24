#pragma once

#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::infinite_infection {

namespace cMusicSelectScene {
inline constexpr Field<std::uintptr_t> music_list{0xD8};
inline constexpr Field<std::uintptr_t> genre_tabs{0xE0};
inline constexpr Field<std::uintptr_t> sort_menu{0xE4};
inline constexpr Field<std::uintptr_t> sort_label_clip{0xEC};
}

namespace cMusicNarrowDownSelect {
inline constexpr Field<std::array<std::int32_t, 8>> tabs{0x74};
inline constexpr Field<std::int32_t> tab_count{0x94};
inline constexpr Field<std::int32_t> current{0x98};
}

namespace sort_menu {
inline constexpr Field<std::int32_t> order{0x4C};
}

namespace cMusicList {
inline constexpr Field<std::uint32_t> wanted_song{0x8C};
inline constexpr Field<std::uint32_t> wanted_difficulty{0x90};
inline constexpr Field<std::uint32_t> player_difficulty{0x94};
inline constexpr Field<std::uintptr_t> entries_begin{0xA4};
inline constexpr Field<std::uintptr_t> entries_end{0xA8};
inline constexpr Field<std::int32_t> cursor{0xB0};
inline constexpr Field<std::int32_t> view_row{0xD4};
inline constexpr std::uintptr_t entry_size = 8;
inline constexpr std::size_t grid_columns = 3;
inline constexpr std::size_t grid_minimum = 10;
}

namespace music_entry {
inline constexpr Field<std::uint32_t> music_id{0x00};
}

}
