#include "core/memory.h"
#include "hook/game_module.h"

#include <catch2/catch_test_macros.hpp>

#include <windows.h>

#include <cstdint>

namespace {

int twice(int value)
{
    return value * 2;
}

HMODULE kernel32()
{
    return GetModuleHandleW(L"kernel32.dll");
}

}

TEST_CASE("an object's address turns back into a pointer to the same object")
{
    int value = 7;
    CHECK(dilemma::pointer_at(dilemma::address_of(&value)) == &value);
}

TEST_CASE("read and write reach the object at an address")
{
    std::uint32_t value = 0x11223344;
    dilemma::write(dilemma::address_of(&value), std::uint32_t{0xAABBCCDD});
    CHECK(value == 0xAABBCCDD);
    CHECK(dilemma::read<std::uint16_t>(dilemma::address_of(&value)) == 0xCCDD);
}

TEST_CASE("a function's address calls the same function")
{
    const std::uintptr_t address = dilemma::address_of(dilemma::game::code_pointer(&twice));
    CHECK(dilemma::function_at<int (*)(int)>(address)(21) == 42);
}

TEST_CASE("a module's base address starts with its image header")
{
    CHECK(dilemma::read<std::uint16_t>(dilemma::game::module_base(kernel32())) == 0x5A4D);
}

TEST_CASE("an export is found by name and a missing one is null")
{
    const auto process_id = dilemma::game::export_of<DWORD(WINAPI*)()>(kernel32(), "GetCurrentProcessId");
    REQUIRE(process_id != nullptr);
    CHECK(process_id() == GetCurrentProcessId());
    CHECK(dilemma::game::export_of<DWORD(WINAPI*)()>(kernel32(), "no_such_export") == nullptr);
}

TEST_CASE("hooking a missing export gives an empty hook")
{
    CHECK_FALSE(static_cast<bool>(dilemma::game::inline_hook_export(kernel32(), "no_such_export", &twice)));
}
