#pragma once

#include "core/memory.h"
#include "games/gravity_wars/edition.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::music_select_layout {

namespace CMusicSelectScene {
inline constexpr PerEdition<Field<std::uintptr_t>> music_list{.gravity_wars{0xDC}, .heavenly_haven{0xD8}};
inline constexpr Field<std::uintptr_t> folders{0xE4};
}

namespace music_list {
inline constexpr Field<std::uint32_t> wanted_song{0x8C};
inline constexpr Field<std::uint32_t> wanted_difficulty{0x90};
inline constexpr Field<std::uint32_t> player_difficulty{0x94};
inline constexpr Field<std::uintptr_t> entries_begin{0xA4};
inline constexpr Field<std::uintptr_t> entries_end{0xA8};
inline constexpr PerEdition<Field<std::int32_t>> cursor{.gravity_wars{0xB0}, .heavenly_haven{0xC8}};
inline constexpr Field<std::int32_t> view_row{0xD8};
inline constexpr Field<std::int32_t> rows{0xE4};
inline constexpr std::uintptr_t entry_size = 8;
inline constexpr std::size_t grid_columns = 3;
inline constexpr std::size_t grid_minimum = 10;
inline constexpr std::size_t shown_rows = 3;
}

namespace selecting_stack {
inline constexpr Field<std::uint8_t> fx_l_tapped{0x16};
inline constexpr Field<std::uint8_t> fx_held{0x18};
}

[[nodiscard]] inline std::uintptr_t list_of(std::uintptr_t scene)
{
    return CMusicSelectScene::music_list->get(scene);
}

}
