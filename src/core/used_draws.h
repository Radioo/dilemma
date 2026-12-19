#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace dilemma {

struct UsedDraw {
    std::uintptr_t address = 0;
    std::uint32_t queued = 0;
    std::uint32_t used = 0;
};

class UsedDraws {
public:
    void start_frame();
    void drawn(const UsedDraw& draw);
    void give_back();
    void take_back();
    void forget_freed(std::uintptr_t block, std::size_t size);

private:
    std::vector<UsedDraw> m_draws;
    std::vector<UsedDraw> m_given_back;
};

}
