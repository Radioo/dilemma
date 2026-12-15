#pragma once

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::status_reads {

using CreditConfirmFn = int(__cdecl*)(int, int, int*);
using CreditStatusFn = int(__cdecl*)(int, int*);
using NetworkStatusFn = int(__cdecl*)(int*, int*, int*);

struct Flag {
    CodeSite load;
    std::uintptr_t after_load;
    game::Global<std::uint8_t> value;
};

template <typename Fn> struct Import {
    CodeSite call;
    game::Global<Fn> slot;
};

struct Layout {
    Flag card_service_open;
    Flag play_service_open;
    CodeSite paseli_usable_result;
    std::uintptr_t after_paseli_usable_result;
    Import<CreditConfirmFn> credit_confirm;
    Import<CreditStatusFn> credit_status;
    Import<NetworkStatusFn> network_status;
};

using Updates = std::uint64_t (*)();

bool install(const Layout& layout, Updates updates);

}
