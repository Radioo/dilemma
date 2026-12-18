#include "core/release_notes.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>
#include <vector>

using dilemma::NoteLine;
using dilemma::plain_note_lines;

TEST_CASE("each kind of markdown becomes plain lines")
{
    const auto [markdown, expected] = GENERATE(table<std::string, std::vector<NoteLine>>({
        {"", {}},
        {"Initial release", {{0, false, "Initial release"}}},
        {"First\r\nsecond", {{0, false, "First"}, {0, false, "second"}}},
        {"## What's Changed\n* one\n* two", {{0, false, "What's Changed"}, {0, true, "one"}, {0, true, "two"}}},
        {"- outer\n  - inner", {{0, true, "outer"}, {1, true, "inner"}}},
        {"- first\n  second", {{0, true, "first"}, {1, false, "second"}}},
        {"1. one\n2. two", {{0, true, "one"}, {0, true, "two"}}},
        {"**bold** and `code` and [a link](page.html)", {{0, false, "bold and code and a link"}}},
        {"a &amp; b &lt;c&gt;", {{0, false, "a & b <c>"}}},
        {"```\nfirst\nsecond\n```", {{0, false, "first"}, {0, false, "second"}}},
    }));

    CHECK(plain_note_lines(markdown) == expected);
}

TEST_CASE("HTML and GitHub's full changelog link are left out")
{
    const std::string markdown = "<!-- Release notes generated using configuration -->\n\n* one\n\n"
                                 "**Full Changelog**: v0.0.4...v0.0.5";

    CHECK(plain_note_lines(markdown) == std::vector<NoteLine>{{0, true, "one"}});
}

TEST_CASE("characters the game's font does not have become close ASCII ones")
{
    CHECK(plain_note_lines("it\xE2\x80\x99s caf\xC3\xA9") == std::vector<NoteLine>{{0, false, "it's cafe"}});
    CHECK(plain_note_lines("\xE6\x9B\xB2") == std::vector<NoteLine>{{0, false, "?"}});
    CHECK(plain_note_lines("a\tb") == std::vector<NoteLine>{{0, false, "a b"}});
}
