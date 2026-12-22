#include "hook/game_module.h"
#include "hook/register_calls.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

namespace {

__declspec(naked) void eax_times_three()
{
    __asm {
        lea eax, [eax + eax * 2]
        ret
    }
}

__declspec(naked) void esi_plus_one()
{
    __asm {
        lea eax, [esi + 1]
        ret
    }
}

__declspec(naked) void half_of_the_int_at_esi()
{
    __asm {
        fild dword ptr [esi]
        fld1
        fadd st(0), st(0)
        fdivp st(1), st(0)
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

__declspec(naked) void eax_times_ten_plus_ecx()
{
    __asm {
        imul eax, eax, 10
        add eax, ecx
        ret
    }
}

__declspec(naked) void eax_times_ten_plus_esi()
{
    __asm {
        imul eax, eax, 10
        add eax, esi
        ret
    }
}

__declspec(naked) void registers_and_arguments_digits()
{
    __asm {
        imul eax, eax, 10
        add eax, ecx
        imul eax, eax, 10
        add eax, edx
        imul eax, eax, 10
        add eax, ebx
        imul eax, eax, 10
        add eax, esi
        imul eax, eax, 10
        add eax, edi
        imul eax, eax, 10
        add eax, [esp + 4]
        imul eax, eax, 10
        add eax, [esp + 8]
        xor ebx, ebx
        xor esi, esi
        xor edi, edi
        ret 4
    }
}

__declspec(naked) void eax_and_three_arguments_digits()
{
    __asm {
        imul eax, eax, 10
        add eax, [esp + 4]
        imul eax, eax, 10
        add eax, [esp + 8]
        imul eax, eax, 10
        add eax, [esp + 12]
        ret 12
    }
}

template <typename Fn> std::uintptr_t code_address(Fn* function)
{
    return dilemma::address_of(dilemma::game::code_pointer(function));
}

}

TEST_CASE("a call with eax returns the eax the called code left")
{
    CHECK(dilemma::register_calls::eax_of_eax_call(code_address(&eax_times_three), 14) == 42);
}

TEST_CASE("a call with esi returns the eax the called code left")
{
    CHECK(dilemma::register_calls::eax_of_esi_call(code_address(&esi_plus_one), 41) == 42);
}

TEST_CASE("a call with esi returns the st0 the called code left")
{
    const int seven = 7;
    const double half
        = dilemma::register_calls::st0_of_esi_call(code_address(&half_of_the_int_at_esi), dilemma::address_of(&seven));
    CHECK(half == 3.5);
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

TEST_CASE("eax_of_eax_ecx_call passes both registers and returns eax")
{
    CHECK(dilemma::register_calls::eax_of_eax_ecx_call(code_address(&eax_times_ten_plus_ecx), 400, 2) == 4002);
}

TEST_CASE("al_of_eax_esi_call passes both registers and returns al")
{
    CHECK(dilemma::register_calls::al_of_eax_esi_call(code_address(&eax_times_ten_plus_esi), 4, 2) == 42);
}

TEST_CASE("a recorded call is made again with every register and argument, however many arguments the callee pops")
{
    using dilemma::register_calls::eax_of_recorded_call;
    CHECK(eax_of_recorded_call(code_address(&registers_and_arguments_digits),
              {.eax = 1, .ecx = 2, .edx = 3, .ebx = 4, .esi = 5, .edi = 6, .first = 7, .second = 8})
        == 12345678);
}

TEST_CASE("a recorded call passes a third argument to a callee that pops three")
{
    using dilemma::register_calls::eax_of_recorded_call;
    CHECK(eax_of_recorded_call(
              code_address(&eax_and_three_arguments_digits), {.eax = 1, .first = 2, .second = 3, .third = 4})
        == 1234);
}
