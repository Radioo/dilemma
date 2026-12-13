#include "core/relocations.h"

#include <catch2/catch_test_macros.hpp>

#include <windows.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace {

constexpr std::uintptr_t delta = 0x02E30000;

void put(std::vector<std::uint8_t>& image, std::uintptr_t rva, std::uint32_t value)
{
    std::memcpy(image.data() + rva, &value, sizeof(value));
}

}

TEST_CASE("a site's file bytes undo the relocation of an address it holds")
{
    std::vector<std::uint8_t> image(0x40, 0xCC);
    image[0x10] = 0xA1;
    put(image, 0x11, 0x1018811C + delta);
    const dilemma::Relocations relocations({0x11}, delta);

    CHECK(relocations.file_bytes(image.data(), 0x10) == std::array<std::uint8_t, 5>{0xA1, 0x1C, 0x81, 0x18, 0x10});
}

TEST_CASE("an address that straddles either end of a site is undone for the bytes inside it")
{
    std::vector<std::uint8_t> image(0x40, 0x90);
    put(image, 0x0E, 0x10171B44 + delta);
    put(image, 0x13, 0x10189268 + delta);
    const dilemma::Relocations relocations({0x0E, 0x13}, delta);

    CHECK(relocations.file_bytes(image.data(), 0x10) == std::array<std::uint8_t, 5>{0x17, 0x10, 0x90, 0x68, 0x92});
}

TEST_CASE("bytes outside every relocation are read as they are")
{
    std::vector<std::uint8_t> image(0x40, 0x00);
    image[0x20] = 0x83;
    image[0x21] = 0xC1;
    image[0x22] = 0x03;
    image[0x23] = 0x3B;
    image[0x24] = 0xC1;
    put(image, 0x25, 0x10158010 + delta);
    const dilemma::Relocations relocations({0x25}, delta);

    CHECK(relocations.file_bytes(image.data(), 0x20) == std::array<std::uint8_t, 5>{0x83, 0xC1, 0x03, 0x3B, 0xC1});
}

TEST_CASE("a module at its preferred base needs no relocation")
{
    std::vector<std::uint8_t> image(0x40, 0x00);
    put(image, 0x11, 0x1018811C);
    const dilemma::Relocations relocations;

    CHECK(relocations.file_bytes(image.data(), 0x10) == std::array<std::uint8_t, 5>{0x00, 0x1C, 0x81, 0x18, 0x10});
}

namespace {

std::uintptr_t file_preferred_base(const wchar_t* path)
{
    std::ifstream file(path, std::ios::binary);
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS32 nt{};
    file.read(reinterpret_cast<char*>(&dos), sizeof(dos));
    file.seekg(dos.e_lfanew);
    file.read(reinterpret_cast<char*>(&nt), sizeof(nt));
    return nt.OptionalHeader.ImageBase;
}

std::vector<std::uint8_t> file_bytes_at(const wchar_t* path, const IMAGE_NT_HEADERS32& nt, std::uint32_t rva)
{
    const auto* section = IMAGE_FIRST_SECTION(&nt);
    for (WORD i = 0; i < nt.FileHeader.NumberOfSections; ++i, ++section) {
        if (rva >= section->VirtualAddress && rva < section->VirtualAddress + section->SizeOfRawData) {
            std::ifstream file(path, std::ios::binary);
            file.seekg(section->PointerToRawData + (rva - section->VirtualAddress));
            std::vector<std::uint8_t> bytes(dilemma::Relocations::site_size);
            file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
            return bytes;
        }
    }
    return {};
}

}

TEST_CASE("a system DLL the loader relocated reads back the bytes of its file")
{
    const HMODULE module = LoadLibraryW(L"dbghelp.dll");
    REQUIRE(module != nullptr);
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    const auto* image = reinterpret_cast<const std::uint8_t*>(base);
    const auto& dos = *reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const auto& nt = *reinterpret_cast<const IMAGE_NT_HEADERS32*>(image + dos.e_lfanew);
    const IMAGE_DATA_DIRECTORY& directory = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    REQUIRE(directory.Size > 0);
    const auto& block = *reinterpret_cast<const IMAGE_BASE_RELOCATION*>(image + directory.VirtualAddress);
    const auto first_entry = *reinterpret_cast<const std::uint16_t*>(&block + 1);
    const std::uint32_t relocated = block.VirtualAddress + (first_entry & 0x0FFF);
    std::array<wchar_t, MAX_PATH> path{};
    REQUIRE(GetModuleFileNameW(module, path.data(), MAX_PATH) != 0);
    REQUIRE(file_preferred_base(path.data()) != base);
    const std::vector<std::uint8_t> on_disk = file_bytes_at(path.data(), nt, relocated);
    REQUIRE(on_disk.size() == dilemma::Relocations::site_size);

    const auto read = dilemma::Relocations::of_module(base).file_bytes(image, relocated);

    CHECK(std::vector<std::uint8_t>(read.begin(), read.end()) == on_disk);
}
