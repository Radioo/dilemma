#include "core/two_dx_file.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

namespace dilemma::two_dx_file {

namespace {

std::vector<std::byte> file_with_a_six_byte_wave()
{
    std::vector<std::byte> file(106);
    file[0x14] = std::byte{1};
    file[0x48] = std::byte{0x4C};
    file[0x50] = std::byte{0x18};
    file[0x54] = std::byte{6};
    file[100] = std::byte{0xAB};
    return file;
}

TEST_CASE("the only sound of a 2dx file is found behind its header", "[two_dx_file]")
{
    std::vector<std::byte> file = file_with_a_six_byte_wave();
    const std::span<std::byte> wave = only_wave(file).value_or(std::span<std::byte>{});
    REQUIRE(wave.size() == 6);
    CHECK(wave.front() == std::byte{0xAB});
}

TEST_CASE("a 2dx file with several sounds has no only sound", "[two_dx_file]")
{
    std::vector<std::byte> file = file_with_a_six_byte_wave();
    file[0x14] = std::byte{2};
    CHECK_FALSE(only_wave(file).has_value());
}

TEST_CASE("a 2dx file cut short has no sound", "[two_dx_file]")
{
    std::vector<std::byte> file = file_with_a_six_byte_wave();
    file[0x54] = std::byte{7};
    CHECK_FALSE(only_wave(file).has_value());
    file[0x48] = std::byte{0xF0};
    CHECK_FALSE(only_wave(file).has_value());
    file.resize(75);
    CHECK_FALSE(only_wave(file).has_value());
}

}

}
