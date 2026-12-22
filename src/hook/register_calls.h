#pragma once

#include <cstdint>

namespace dilemma::register_calls {

struct EaxEcxCall {
    std::uintptr_t eax = 0;
    std::uintptr_t ecx = 0;
    std::uintptr_t first = 0;
    std::uintptr_t second = 0;
};

struct RecordedCall {
    std::uintptr_t eax = 0;
    std::uintptr_t ecx = 0;
    std::uintptr_t edx = 0;
    std::uintptr_t ebx = 0;
    std::uintptr_t esi = 0;
    std::uintptr_t edi = 0;
    std::uintptr_t first = 0;
    std::uintptr_t second = 0;
    std::uintptr_t third = 0;
    std::uintptr_t fourth = 0;
};

int eax_of_recorded_call(std::uintptr_t function, const RecordedCall& call);
int eax_of_eax_call(std::uintptr_t function, std::uintptr_t eax_value);
[[nodiscard]] std::uintptr_t eax_of_eax_ecx_call(
    std::uintptr_t function, std::uintptr_t eax_value, std::uintptr_t ecx_value);
[[nodiscard]] std::uint8_t al_of_eax_esi_call(
    std::uintptr_t function, std::uintptr_t eax_value, std::uintptr_t esi_value);
[[nodiscard]] int eax_of_esi_call(std::uintptr_t function, std::uintptr_t esi_value);
double st0_of_esi_call(std::uintptr_t function, std::uintptr_t esi_value);
[[nodiscard]] double st0_of_edx_esi_call(
    std::uintptr_t function, std::uintptr_t edx_value, std::uintptr_t esi_value, std::uintptr_t argument);
[[nodiscard]] std::uint8_t al_of_eax_ecx_call(std::uintptr_t function, const EaxEcxCall& call);

}
