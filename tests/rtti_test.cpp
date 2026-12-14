#include "core/rtti.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>

namespace {

using dilemma::address_of;

struct FakeClass {
    std::array<std::uintptr_t, 2> own_type{};
    std::array<std::uintptr_t, 2> base_type{};
    std::array<std::uintptr_t, 1> own_base{};
    std::array<std::uintptr_t, 1> base_base{};
    std::array<std::uintptr_t, 2> base_classes{};
    std::array<std::uintptr_t, 4> hierarchy{};
    std::array<std::uintptr_t, 5> locator{};
    std::array<std::uintptr_t, 2> vtable{};
    std::array<std::uintptr_t, 1> object{};

    FakeClass()
    {
        own_base[0] = address_of(own_type.data());
        base_base[0] = address_of(base_type.data());
        base_classes = {address_of(own_base.data()), address_of(base_base.data())};
        hierarchy = {0, 0, 2, address_of(base_classes.data())};
        locator = {0, 0, 0, address_of(own_type.data()), address_of(hierarchy.data())};
        vtable[0] = address_of(locator.data());
        object[0] = address_of(&vtable[1]);
    }

    [[nodiscard]] std::uintptr_t instance() const { return address_of(object.data()); }
};

}

TEST_CASE("an object derives from a base class its hierarchy lists")
{
    const FakeClass fake;
    const std::array types{address_of(fake.base_type.data())};
    CHECK(dilemma::rtti::derives_from(fake.instance(), types));
}

TEST_CASE("an object derives from its own class")
{
    const FakeClass fake;
    const std::array types{address_of(fake.own_type.data())};
    CHECK(dilemma::rtti::derives_from(fake.instance(), types));
}

TEST_CASE("an object does not derive from a class its hierarchy does not list")
{
    const FakeClass fake;
    const std::array<std::uintptr_t, 1> types{0x1234};
    CHECK_FALSE(dilemma::rtti::derives_from(fake.instance(), types));
}
