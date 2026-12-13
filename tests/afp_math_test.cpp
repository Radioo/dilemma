#include "core/afp_math.h"

#include <catch2/catch_test_macros.hpp>

using namespace dilemma::afp_math;

TEST_CASE("an outer matrix scales and moves what the inner one placed")
{
    const Matrix outer{0.5F, 0.0F, 0.0F, 0.5F, 100.0F, 200.0F};
    const Matrix inner = translation(10.0F, 20.0F);
    CHECK(multiply(outer, inner) == Matrix{0.5F, 0.0F, 0.0F, 0.5F, 105.0F, 210.0F});
}

TEST_CASE("the identity changes nothing")
{
    const Matrix m{0.7F, 0.1F, -0.1F, 0.7F, 3.0F, 4.0F};
    CHECK(multiply(identity, m) == m);
    CHECK(multiply(m, identity) == m);
}

TEST_CASE("an outer colour transform applies after the inner one")
{
    const Color fade{{1.0F, 1.0F, 1.0F, 0.5F}, {0.0F, 0.0F, 0.0F, 0.0F}};
    const Color green{{0.5F, 1.0F, 0.25F, 1.0F}, {0.0F, 0.25F, 0.0F, 0.0F}};
    CHECK(compose(fade, green) == Color{{0.5F, 1.0F, 0.25F, 0.5F}, {0.0F, 0.25F, 0.0F, 0.0F}});
    const Color dim{{0.5F, 0.5F, 0.5F, 1.0F}, {0.125F, 0.0F, 0.0F, 0.0F}};
    CHECK(compose(dim, green) == Color{{0.25F, 0.5F, 0.125F, 1.0F}, {0.125F, 0.125F, 0.0F, 0.0F}});
}

TEST_CASE("no tint composes to the other transform")
{
    const Color green{{0.5F, 1.0F, 0.25F, 1.0F}, {0.0F, 0.25F, 0.0F, 0.0F}};
    CHECK(compose(no_tint, green) == green);
    CHECK(compose(green, no_tint) == green);
}
