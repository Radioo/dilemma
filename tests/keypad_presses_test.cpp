#include "core/keypad_presses.h"

#include <catch2/catch_test_macros.hpp>

namespace {

constexpr std::size_t digit_five = 5;

}

TEST_CASE("a key held at the last poll is not pressed again")
{
    dilemma::KeypadBytes held{};
    held.at(digit_five) = 1;

    CHECK(dilemma::keypad_presses(held, held) == dilemma::KeypadBytes{});
}

TEST_CASE("a key held now and not at the last poll is pressed")
{
    dilemma::KeypadBytes held{};
    held.at(digit_five) = 1;

    dilemma::KeypadBytes expected{};
    expected.at(digit_five) = 1;
    CHECK(dilemma::keypad_presses(held, dilemma::KeypadBytes{}) == expected);
}

TEST_CASE("a released key is not pressed")
{
    dilemma::KeypadBytes previous{};
    previous.at(digit_five) = 1;

    CHECK(dilemma::keypad_presses(dilemma::KeypadBytes{}, previous) == dilemma::KeypadBytes{});
}
