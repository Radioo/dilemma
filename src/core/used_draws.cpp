#include "core/used_draws.h"

#include "core/memory.h"

namespace dilemma {

void UsedDraws::start_frame()
{
    m_draws.clear();
    m_given_back.clear();
}

void UsedDraws::drawn(const UsedDraw& draw)
{
    m_draws.push_back(draw);
}

void UsedDraws::give_back()
{
    for (const UsedDraw& draw : m_draws) {
        if (read<std::uint32_t>(draw.address) == draw.used) {
            write(draw.address, draw.queued);
            m_given_back.push_back(draw);
        }
    }
}

void UsedDraws::take_back()
{
    for (const UsedDraw& draw : m_given_back) {
        if (read<std::uint32_t>(draw.address) == draw.queued) {
            write(draw.address, draw.used);
        }
    }
    m_given_back.clear();
}

void UsedDraws::forget_freed(std::uintptr_t block, std::size_t size)
{
    const auto in_block = [block, size](const UsedDraw& draw) { return draw.address - block < size; };
    std::erase_if(m_draws, in_block);
    std::erase_if(m_given_back, in_block);
}

}
