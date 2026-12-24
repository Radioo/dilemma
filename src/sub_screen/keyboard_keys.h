#pragma once

#include <span>
#include <string_view>

namespace dilemma::sub_screen {

enum class KeyAction {
    type,
    space,
    switch_board,
    erase,
    voice,
    half_voice,
    resize
};

struct KeyPlan {
    std::string_view name;
    KeyAction action = KeyAction::type;
    wchar_t letter = 0;
};

[[nodiscard]] std::span<const KeyPlan> kana_keys();
[[nodiscard]] std::span<const KeyPlan> latin_keys();

}
