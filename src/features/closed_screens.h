#pragma once

#include <cstdint>
#include <unordered_map>

namespace dilemma::closed_screens {

class ClosedScreens {
public:
    void drawn(std::uintptr_t screen, std::uint64_t update);
    void closed(std::uintptr_t screen, std::uint64_t update);
    [[nodiscard]] bool keeps_last_picture(std::uint64_t update) const;

private:
    std::unordered_map<std::uintptr_t, std::uint64_t> m_last_drawn;
    std::uint64_t m_kept_update = 0;
};

}
