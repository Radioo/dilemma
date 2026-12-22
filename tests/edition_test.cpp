#include "games/gravity_wars/edition.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::gravity_wars::Edition;
using dilemma::gravity_wars::PerEdition;
using dilemma::gravity_wars::run_on;

TEST_CASE("a value kept per edition is read as the running edition's own")
{
    constexpr PerEdition<int> address{.gravity_wars = 0x1CD6, .heavenly_haven = 0x22EE};

    run_on(Edition::heavenly_haven);
    CHECK(*address == 0x22EE);

    run_on(Edition::gravity_wars);
    CHECK(*address == 0x1CD6);
}
