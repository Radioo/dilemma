#include "core/memory.h"
#include "features/play_offsets.h"
#include "features/profile_settings.h"
#include "hook/game_module.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <string_view>

namespace play_offsets = dilemma::play_offsets;
namespace profile_settings = dilemma::profile_settings;

namespace {

std::uintptr_t __cdecl found_node(std::uintptr_t, std::uintptr_t, const char*)
{
    return 1;
}

int __cdecl stored_offsets(std::uintptr_t, std::uintptr_t, const char* path, int, void* destination, int)
{
    const std::int8_t value = std::string_view{path} == "audio_offset" ? 5 : -7;
    dilemma::write(dilemma::address_of(destination), value);
    return 0;
}

void load_profile()
{
    profile_settings::read(dilemma::address_of(dilemma::game::code_pointer(&found_node)),
        dilemma::address_of(dilemma::game::code_pointer(&stored_offsets)), 1);
}

void leave_matching()
{
    play_offsets::follow({.matching = false, .first_track = false, .held = {}, .audio_editable = true});
}

void first_matching()
{
    leave_matching();
    play_offsets::follow({.matching = true, .first_track = true, .held = {}, .audio_editable = true});
}

}

TEST_CASE("The first matching screen of a credit takes the offsets the profile load returned")
{
    load_profile();
    first_matching();
    CHECK(play_offsets::value(play_offsets::audio) == 5);
    CHECK(play_offsets::value(play_offsets::video) == -7);
}

TEST_CASE("A first matching screen with no profile load starts both offsets at 0")
{
    play_offsets::set(play_offsets::audio, 3);
    play_offsets::set(play_offsets::video, 4);
    load_profile();
    first_matching();
    first_matching();
    CHECK_FALSE(play_offsets::any_set());
}

TEST_CASE("The matching screens of later tracks keep the offsets of the credit")
{
    load_profile();
    first_matching();
    leave_matching();
    play_offsets::follow({.matching = true, .first_track = false, .held = {}, .audio_editable = true});
    CHECK(play_offsets::value(play_offsets::audio) == 5);
    CHECK(play_offsets::value(play_offsets::video) == -7);
}

TEST_CASE("Keys typed on the matching screen move the offsets")
{
    first_matching();
    play_offsets::set(play_offsets::video, 0);
    play_offsets::follow(
        {.matching = true, .first_track = true, .held = play_offsets::Keypad{}, .audio_editable = true});
    play_offsets::Keypad held{};
    held[9] = 1;
    play_offsets::follow({.matching = true, .first_track = true, .held = held, .audio_editable = true});
    play_offsets::follow(
        {.matching = true, .first_track = true, .held = play_offsets::Keypad{}, .audio_editable = true});
    CHECK(play_offsets::value(play_offsets::video) == 1);
}
