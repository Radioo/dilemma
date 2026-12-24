#include "features/fast_slow_options.h"

#include <catch2/catch_test_macros.hpp>

#include <optional>

namespace options = dilemma::fast_slow_options;
using dilemma::near_timing::Grade;

TEST_CASE("with nothing chosen, FAST and SLOW show for NEAR only, in the middle, without milliseconds")
{
    options::choose({});
    CHECK(options::place() == options::Place::standard);
    CHECK(options::words() == Grade::near_hit);
    CHECK(options::milliseconds() == std::nullopt);
    CHECK_FALSE(options::swapped());
}

TEST_CASE("every choice is kept")
{
    options::choose({.place = 1, .words = 1, .milliseconds = 3, .swapped = 1});
    CHECK(options::place() == options::Place::upper_plus);
    CHECK(options::words() == Grade::critical);
    CHECK(options::milliseconds() == Grade::exact);
    CHECK(options::swapped());
    options::choose({});
}

TEST_CASE("a choice this version does not know means the default")
{
    options::choose({.place = 9, .words = -1, .milliseconds = 4, .swapped = 0});
    CHECK(options::choices() == options::Choices{});
}
