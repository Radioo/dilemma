#include "core/relocations.h"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <utility>

namespace dilemma {

namespace {

constexpr std::size_t dword_size = sizeof(std::uint32_t);
constexpr int entry_type_shift = 12;
constexpr std::uint16_t entry_offset_mask = 0x0FFF;

const IMAGE_NT_HEADERS32& nt_headers(const std::uint8_t* image)
{
    const auto& dos = *reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    return *reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos.e_lfanew);
}

std::uintptr_t preferred_base(std::uintptr_t base)
{
    std::array<wchar_t, MAX_PATH> path{};
    if (GetModuleFileNameW(reinterpret_cast<HMODULE>(base), path.data(), MAX_PATH) == 0) {
        return base;
    }
    std::ifstream file(path.data(), std::ios::binary);
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS32 nt{};
    if (!file.read(reinterpret_cast<char*>(&dos), sizeof(dos)) || !file.seekg(dos.e_lfanew)
        || !file.read(reinterpret_cast<char*>(&nt), sizeof(nt))) {
        return base;
    }
    return nt.OptionalHeader.ImageBase;
}

void append_high_low_rvas(std::vector<std::uint32_t>& rvas, const IMAGE_BASE_RELOCATION& block)
{
    const auto* entries = reinterpret_cast<const std::uint16_t*>(&block + 1);
    const std::size_t count = (block.SizeOfBlock - sizeof(IMAGE_BASE_RELOCATION)) / sizeof(std::uint16_t);
    for (std::size_t i = 0; i < count; ++i) {
        if ((entries[i] >> entry_type_shift) == IMAGE_REL_BASED_HIGHLOW) {
            rvas.push_back(block.VirtualAddress + (entries[i] & entry_offset_mask));
        }
    }
}

std::vector<std::uint32_t> high_low_rvas(const std::uint8_t* image)
{
    const IMAGE_DATA_DIRECTORY& directory
        = nt_headers(image).OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    std::vector<std::uint32_t> rvas;
    std::uint32_t offset = 0;
    while (offset + sizeof(IMAGE_BASE_RELOCATION) <= directory.Size) {
        const auto& block = *reinterpret_cast<const IMAGE_BASE_RELOCATION*>(image + directory.VirtualAddress + offset);
        if (block.SizeOfBlock < sizeof(IMAGE_BASE_RELOCATION)) {
            break;
        }
        append_high_low_rvas(rvas, block);
        offset += block.SizeOfBlock;
    }
    std::ranges::sort(rvas);
    return rvas;
}

}

Relocations::Relocations(std::vector<std::uint32_t> rvas, std::uintptr_t delta)
    : m_rvas(std::move(rvas)), m_delta(delta)
{
}

Relocations Relocations::of_module(std::uintptr_t base)
{
    const std::uintptr_t delta = base - preferred_base(base);
    if (delta == 0) {
        return {};
    }
    return {high_low_rvas(reinterpret_cast<const std::uint8_t*>(base)), delta};
}

std::array<std::uint8_t, Relocations::site_size> Relocations::file_bytes(
    const std::uint8_t* image, std::uintptr_t rva) const
{
    std::array<std::uint8_t, site_size> bytes{};
    std::memcpy(bytes.data(), image + rva, bytes.size());
    const std::uintptr_t first = rva < dword_size - 1 ? 0 : rva - (dword_size - 1);
    for (auto it = std::ranges::lower_bound(m_rvas, first); it != m_rvas.end() && *it < rva + site_size; ++it) {
        undo_relocation(bytes, image, rva, *it);
    }
    return bytes;
}

void Relocations::undo_relocation(
    SiteBytes& bytes, const std::uint8_t* image, std::uintptr_t rva, std::uint32_t at) const
{
    std::uint32_t value = 0;
    std::memcpy(&value, image + at, sizeof(value));
    value -= static_cast<std::uint32_t>(m_delta);
    std::array<std::uint8_t, dword_size> file_value{};
    std::memcpy(file_value.data(), &value, sizeof(value));
    for (std::size_t k = 0; k < dword_size; ++k) {
        const std::uintptr_t position = at + k;
        if (position >= rva && position < rva + site_size) {
            bytes[position - rva] = file_value[k];
        }
    }
}

}
