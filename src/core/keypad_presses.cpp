#include "core/keypad_presses.h"

namespace dilemma {

KeypadBytes keypad_presses(const KeypadBytes& held, const KeypadBytes& previous)
{
    KeypadBytes presses{};
    for (std::size_t key = 0; key < keypad_keys; ++key) {
        presses.at(key) = held.at(key) != 0 && previous.at(key) == 0 ? 1 : 0;
    }
    return presses;
}

}
