#include "core/carried_request.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("a request carried from one update is taken on the next")
{
    dilemma::CarriedRequest request;
    request.carry(101);
    CHECK(request.take(102));
}

TEST_CASE("a carried request is taken once")
{
    dilemma::CarriedRequest request;
    request.carry(101);
    static_cast<void>(request.take(102));
    CHECK_FALSE(request.take(102));
}

TEST_CASE("a carried request nobody took on the next update is dropped")
{
    dilemma::CarriedRequest request;
    request.carry(101);
    CHECK_FALSE(request.take(104));
    CHECK_FALSE(request.take(102));
}

TEST_CASE("without a carried request there is nothing to take")
{
    dilemma::CarriedRequest request;
    CHECK_FALSE(request.take(102));
}
