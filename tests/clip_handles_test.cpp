#include "core/clip_handles.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

using dilemma::address_of;

namespace {

struct Handle {
    std::array<char, 8> picture{};
    std::int32_t clip = 0;
    std::array<char, 8> name{};
    std::uint32_t package = 0;

    friend bool operator==(const Handle&, const Handle&) = default;
};

constexpr Handle used{.picture{"code_u"}, .clip = 7, .name{"name"}, .package = 3};
constexpr Handle empty{.picture{}, .clip = -18, .name{}, .package = 0};
constexpr dilemma::ClipHandles layout{.size = sizeof(Handle), .clip{offsetof(Handle, clip)}};

}

TEST_CASE(
    "a handle the extra draw takes over does not remember the picture package of the frame's draw", "[clip_handles]")
{
    std::array handles{used, used, used, used};
    layout.empty(address_of(handles.data()), 1, 3);
    CHECK(handles == std::array{used, empty, empty, used});
}

TEST_CASE("no handle changes when the draw used none", "[clip_handles]")
{
    std::array handles{used, used};
    layout.empty(address_of(handles.data()), 2, 2);
    CHECK(handles == std::array{used, used});
}
