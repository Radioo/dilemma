#include "core/wave_sound.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

namespace dilemma {

namespace {

void add_text(std::vector<std::byte>& bytes, std::string_view text)
{
    std::ranges::transform(text, std::back_inserter(bytes), [](char letter) { return static_cast<std::byte>(letter); });
}

void add_words(std::vector<std::byte>& bytes, std::initializer_list<int> words)
{
    for (const int word : words) {
        bytes.push_back(static_cast<std::byte>(word & 0xFF));
        bytes.push_back(static_cast<std::byte>((word >> 8) & 0xFF));
    }
}

std::vector<std::byte> four_samples_of_microsoft_adpcm()
{
    std::vector<std::byte> wave;
    add_text(wave, "RIFF");
    add_words(wave, {78, 0});
    add_text(wave, "WAVEfmt ");
    add_words(wave, {50, 0, 2, 1, 44100, 0, 22050, 1, 8, 4, 32, 4, 7});
    add_words(wave, {256, 0, 512, -256, 0, 0, 192, 64, 240, 0, 460, -208, 392, -232});
    add_text(wave, "data");
    add_words(wave, {8, 0});
    wave.push_back(std::byte{0});
    add_words(wave, {16, 200, 100});
    wave.push_back(std::byte{0x10});
    return wave;
}

TEST_CASE("a Microsoft ADPCM sound becomes 16 bit samples", "[wave_sound]")
{
    std::vector<std::byte> wave = four_samples_of_microsoft_adpcm();
    const WaveSound sound = decode_wave(wave).value_or(WaveSound{});
    std::vector<std::byte> samples;
    add_words(samples, {100, 200, 216, 216});
    CHECK(sound.samples == samples);
    std::vector<std::byte> format;
    add_words(format, {1, 1, 44100, 0, 22664, 1, 2, 16});
    CHECK(std::ranges::equal(format, std::span{sound.format}.first(16)));
}

TEST_CASE("a wave without encoded data is left alone", "[wave_sound]")
{
    std::vector<std::byte> wave = four_samples_of_microsoft_adpcm();
    CHECK_FALSE(decode_wave(std::span{wave}.first(60)).has_value());
    wave[20] = std::byte{1};
    CHECK_FALSE(decode_wave(wave).has_value());
    CHECK_FALSE(decode_wave({}).has_value());
}

}

}
