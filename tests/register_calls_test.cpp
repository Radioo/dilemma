#include "hook/game_module.h"
#include "hook/register_calls.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

namespace {

__declspec(naked) void esi_plus_one()
{
    __asm {
        lea eax, [esi + 1]
        ret
    }
}

__declspec(naked) void edx_esi_argument_digits()
{
    __asm {
        imul eax, edx, 100
        imul ecx, esi, 10
        add eax, ecx
        add eax, [esp + 4]
        push eax
        fild dword ptr [esp]
        pop eax
        ret 4
    }
}

__declspec(naked) void eax_ecx_first_second_base4()
{
    __asm {
        shl eax, 2
        add eax, ecx
        shl eax, 2
        add eax, [esp + 4]
        shl eax, 2
        add eax, [esp + 8]
        ret 8
    }
}

template <typename Fn> std::uintptr_t code_address(Fn* function)
{
    return dilemma::address_of(dilemma::game::code_pointer(function));
}

}

TEST_CASE("a call with esi returns the eax the called code left")
{
    CHECK(dilemma::register_calls::eax_of_esi_call(code_address(&esi_plus_one), 41) == 42);
}

TEST_CASE("a call with edx, esi and one argument the callee pops returns the st0 the called code left")
{
    using dilemma::register_calls::st0_of_edx_esi_call;
    CHECK(st0_of_edx_esi_call(code_address(&edx_esi_argument_digits), 1, 2, 3) == 123.0);
    CHECK(st0_of_edx_esi_call(code_address(&edx_esi_argument_digits), 4, 5, 6) == 456.0);
}

TEST_CASE("a call with eax, ecx and two arguments the callee pops returns the al the called code left")
{
    using dilemma::register_calls::al_of_eax_ecx_call;
    CHECK(al_of_eax_ecx_call(code_address(&eax_ecx_first_second_base4), {.eax = 3, .ecx = 2, .first = 1, .second = 0})
        == 228);
    CHECK(al_of_eax_ecx_call(code_address(&eax_ecx_first_second_base4), {.eax = 0, .ecx = 1, .first = 2, .second = 3})
        == 27);
}
