#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace dilemma {

class Relocations {
public:
    static constexpr std::size_t site_size = 5;

    Relocations() = default;
    Relocations(std::vector<std::uint32_t> rvas, std::uintptr_t delta);

    [[nodiscard]] static Relocations of_module(std::uintptr_t base);

    [[nodiscard]] std::array<std::uint8_t, site_size> file_bytes(const std::uint8_t* image, std::uintptr_t rva) const;

private:
    using SiteBytes = std::array<std::uint8_t, site_size>;

    void undo_relocation(SiteBytes& bytes, const std::uint8_t* image, std::uintptr_t rva, std::uint32_t at) const;

    std::vector<std::uint32_t> m_rvas;
    std::uintptr_t m_delta = 0;
};

}
