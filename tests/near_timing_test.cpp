#include "features/near_timing.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>

namespace near_timing = dilemma::near_timing;

TEST_CASE("an early NEAR counts as FAST and a late one as SLOW")
{
    near_timing::reset();
    near_timing::record(-5);
    near_timing::record(-1);
    near_timing::record(3);
    CHECK(near_timing::counts()[static_cast<std::size_t>(near_timing::Timing::fast)] == 2);
    CHECK(near_timing::counts()[static_cast<std::size_t>(near_timing::Timing::slow)] == 1);
    CHECK(near_timing::total() == 3);
}

TEST_CASE("the latest NEAR is reported only inside its window")
{
    near_timing::reset();
    CHECK_FALSE(near_timing::latest_within(std::chrono::hours{1}).has_value());
    near_timing::record(-2);
    CHECK(near_timing::latest_within(std::chrono::hours{1}) == near_timing::Timing::fast);
    near_timing::record(2);
    CHECK(near_timing::latest_within(std::chrono::hours{1}) == near_timing::Timing::slow);
    CHECK_FALSE(near_timing::latest_within(std::chrono::steady_clock::duration::zero()).has_value());
}

TEST_CASE("a reset clears the counts and the latest NEAR")
{
    near_timing::record(-2);
    near_timing::reset();
    CHECK(near_timing::total() == 0);
    CHECK_FALSE(near_timing::latest_within(std::chrono::hours{1}).has_value());
}
