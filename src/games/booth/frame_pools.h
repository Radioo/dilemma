#pragma once

#include "games/booth/game_layout.h"

#include <array>
#include <cstdint>
#include <vector>

namespace dilemma::booth {

class FramePools {
public:
    void save();
    void restore() const;

private:
    std::uint32_t m_draw_sprites = 0;
    std::uint32_t m_mc_refs = 0;
    std::array<std::uint16_t, layout::glyph_list::priorities> m_glyph_counts{};
    std::vector<std::uint8_t> m_glyph_vertices;
    std::vector<std::uint8_t> m_glyph_entries;
};

}
