#include "core/s3v_file.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

namespace dilemma::s3v_file {

namespace {

std::vector<std::byte> file_with_ten_bytes_of_audio()
{
    std::vector<std::byte> file(42);
    file[10] = std::byte{'S'};
    file[11] = std::byte{'3'};
    file[12] = std::byte{'V'};
    file[13] = std::byte{'0'};
    file[18] = std::byte{10};
    return file;
}

TEST_CASE("the end of an s3v file tells how much audio stands in front", "[s3v_file]")
{
    CHECK(audio_size(file_with_ten_bytes_of_audio()) == 10U);
}

TEST_CASE("a file that is not an s3v file holds no audio", "[s3v_file]")
{
    std::vector<std::byte> file = file_with_ten_bytes_of_audio();
    file[13] = std::byte{'P'};
    CHECK_FALSE(audio_size(file).has_value());
    CHECK_FALSE(audio_size(std::vector<std::byte>(31)).has_value());
}

TEST_CASE("an s3v file cut short holds no audio", "[s3v_file]")
{
    std::vector<std::byte> file = file_with_ten_bytes_of_audio();
    file[18] = std::byte{11};
    CHECK_FALSE(audio_size(file).has_value());
}

}

}
