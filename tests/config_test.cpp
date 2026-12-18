#include "core/config.h"

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>

namespace {

std::filesystem::path fresh_ini(const char* name)
{
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove(path);
    return path;
}

}

TEST_CASE("a missing ini is created with the defaults")
{
    const std::filesystem::path ini = fresh_ini("dilemma_config_defaults.ini");

    const dilemma::Config config = dilemma::load_config(ini);

    CHECK(std::filesystem::exists(ini));
    CHECK(config.fps);
    CHECK(config.audio_backend == dilemma::AudioBackend::direct_sound);
    CHECK(config.asio_device.empty());
    CHECK(config.asio_outputs == 2);
    CHECK(config.audio_offset_ms == 0.0);
    CHECK(config.release_check);
    CHECK(dilemma::load_config(ini).fps);
    std::filesystem::remove(ini);
}

TEST_CASE("every ini key is read")
{
    const std::filesystem::path ini = fresh_ini("dilemma_config_all.ini");
    std::ofstream(ini) << "[fps]\nenabled=0\n[audio]\nbackend=asio\nasio_device=FlexASIO\nasio_outputs=8\n"
                          "offset_ms=12.5\n[updates]\ncheck=0\n";

    const dilemma::Config config = dilemma::load_config(ini);

    CHECK_FALSE(config.fps);
    CHECK(config.audio_backend == dilemma::AudioBackend::asio);
    CHECK(config.asio_device == "FlexASIO");
    CHECK(config.asio_outputs == 8);
    CHECK(config.audio_offset_ms == 12.5);
    CHECK_FALSE(config.release_check);
    std::filesystem::remove(ini);
}

TEST_CASE("the song offset may move the music earlier")
{
    const std::filesystem::path ini = fresh_ini("dilemma_config_delay.ini");
    std::ofstream(ini) << "[audio]\noffset_ms=-40\n";

    CHECK(dilemma::load_config(ini).audio_offset_ms == -40.0);
    std::filesystem::remove(ini);
}

TEST_CASE("an output count dilemma has no layout for means stereo")
{
    const std::filesystem::path ini = fresh_ini("dilemma_config_outputs.ini");
    std::ofstream(ini) << "[audio]\nasio_outputs=6\n";

    CHECK(dilemma::load_config(ini).asio_outputs == 2);
    std::filesystem::remove(ini);
}
