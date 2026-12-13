#include "games/booth/frame_pools.h"

#include "core/memory.h"

#include <cstring>
#include <numeric>

namespace dilemma::booth {

namespace {

using namespace layout;

void copy_out(std::vector<std::uint8_t>& to, std::uintptr_t from, std::size_t size)
{
    to.resize(size);
    std::memcpy(to.data(), pointer_at(from), size);
}

void copy_in(std::uintptr_t to, const std::vector<std::uint8_t>& from)
{
    std::memcpy(pointer_at(to), from.data(), from.size());
}

}

void FramePools::save()
{
    const std::uintptr_t glyphs = game::address(globals::glyph_list);
    m_draw_sprites = globals::draw_sprite_count.get();
    m_mc_refs = globals::mc_ref_count.get();
    m_glyph_counts = read<decltype(m_glyph_counts)>(glyph_list::counts.get(glyphs));
    const std::size_t glyph_total = std::accumulate(m_glyph_counts.begin(), m_glyph_counts.end(), std::size_t{0});
    copy_out(m_glyph_vertices, glyph_list::vertices.get(glyphs), glyph_total * glyph_list::vertex_bytes);
    copy_out(m_glyph_entries, glyph_list::entries.get(glyphs), glyph_total * glyph_list::entry_bytes);
}

void FramePools::restore() const
{
    const std::uintptr_t glyphs = game::address(globals::glyph_list);
    globals::draw_sprite_count.set(m_draw_sprites);
    globals::mc_ref_count.set(m_mc_refs);
    write(glyph_list::counts.get(glyphs), m_glyph_counts);
    copy_in(glyph_list::vertices.get(glyphs), m_glyph_vertices);
    copy_in(glyph_list::entries.get(glyphs), m_glyph_entries);
}

}
