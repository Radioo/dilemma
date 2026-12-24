#include "core/latest_job.h"

#include <catch2/catch_test_macros.hpp>

namespace dilemma {

namespace {

TEST_CASE("a finished job can be taken once", "[latest_job]")
{
    LatestJob<int> job;
    CHECK_FALSE(job.unfinished());
    job.ask("a");
    CHECK(job.unfinished());
    CHECK(job.wait_for_job() == "a");
    CHECK(job.unfinished());
    job.finish("a", 7);
    CHECK_FALSE(job.unfinished());
    CHECK(job.take("a") == 7);
    CHECK_FALSE(job.take("a").has_value());
}

TEST_CASE("a newer request drops the result of the older one", "[latest_job]")
{
    LatestJob<int> job;
    job.ask("a");
    CHECK(job.wait_for_job() == "a");
    job.ask("b");
    job.finish("a", 7);
    CHECK(job.unfinished());
    CHECK_FALSE(job.take("a").has_value());
    CHECK(job.wait_for_job() == "b");
    job.finish("b", 8);
    CHECK(job.take("b") == 8);
}

TEST_CASE("asking again for the job at hand does not start it over", "[latest_job]")
{
    LatestJob<int> job;
    job.ask("a");
    CHECK(job.wait_for_job() == "a");
    job.ask("a");
    job.finish("a", 7);
    job.ask("a");
    CHECK(job.take("a") == 7);
}

TEST_CASE("a result is only given to the one who asked for it", "[latest_job]")
{
    LatestJob<int> job;
    job.ask("a");
    CHECK(job.wait_for_job() == "a");
    job.finish("a", 7);
    CHECK_FALSE(job.take("b").has_value());
    CHECK(job.take("a") == 7);
}

}

}
