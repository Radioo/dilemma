#include "hook/register_calls.h"

#include <cstddef>

namespace dilemma::register_calls {

constexpr std::size_t register_size = sizeof(std::uint32_t);
static_assert(sizeof(std::uintptr_t) == register_size);
static_assert(offsetof(EaxEcxCall, eax) == 0);
static_assert(offsetof(EaxEcxCall, ecx) == register_size);
static_assert(offsetof(EaxEcxCall, first) == 2 * register_size);
static_assert(offsetof(EaxEcxCall, second) == 3 * register_size);

__declspec(naked) int eax_of_esi_call(std::uintptr_t, std::uintptr_t)
{
    __asm {
        push esi
        mov esi, [esp + 12]
        call dword ptr [esp + 8]
        pop esi
        ret
    }
}

__declspec(naked) double st0_of_edx_esi_call(std::uintptr_t, std::uintptr_t, std::uintptr_t, std::uintptr_t)
{
    __asm {
        push esi
        mov edx, [esp + 12]
        mov esi, [esp + 16]
        push dword ptr [esp + 20]
        call dword ptr [esp + 12]
        pop esi
        ret
    }
}

__declspec(naked) std::uint8_t al_of_eax_ecx_call(std::uintptr_t, const EaxEcxCall&)
{
    __asm {
        push esi
        mov esi, [esp + 12]
        push dword ptr [esi + 12]
        push dword ptr [esi + 8]
        mov eax, [esi]
        mov ecx, [esi + 4]
        call dword ptr [esp + 16]
        pop esi
        ret
    }
}

}
