#include "features/keypad_taps.h"

#include "core/key_taps.h"
#include "core/memory.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::keypad_taps {

namespace {

using GetStatusFn = int(__cdecl*)(void* status, int unit);

constexpr Field<std::uint32_t> keys_held{18};

GetStatusFn g_get_status = nullptr;
KeyTaps g_taps;

int __cdecl get_status(void* status, int unit)
{
    const int result = g_get_status(status, unit);
    const std::uintptr_t address = address_of(status);
    keys_held.set(address, keys_held.get(address) | g_taps.held_on_next_poll());
    return result;
}

}

void install(std::uintptr_t get_status_import)
{
    const std::uintptr_t slot = game::address(get_status_import);
    g_get_status = read<GetStatusFn>(slot);
    game::replace_import(slot, &get_status);
}

void tap(int key)
{
    g_taps.tap(key);
}

}
