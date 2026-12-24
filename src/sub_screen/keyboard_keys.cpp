#include "sub_screen/keyboard_keys.h"

#include <array>

namespace dilemma::sub_screen {

namespace {

constexpr std::array kana_board{
    KeyPlan{.name = "a", .letter = L'あ'},
    KeyPlan{.name = "i", .letter = L'い'},
    KeyPlan{.name = "u", .letter = L'う'},
    KeyPlan{.name = "e", .letter = L'え'},
    KeyPlan{.name = "o", .letter = L'お'},
    KeyPlan{.name = "ka", .letter = L'か'},
    KeyPlan{.name = "ki", .letter = L'き'},
    KeyPlan{.name = "ku", .letter = L'く'},
    KeyPlan{.name = "ke", .letter = L'け'},
    KeyPlan{.name = "ko", .letter = L'こ'},
    KeyPlan{.name = "sa", .letter = L'さ'},
    KeyPlan{.name = "si", .letter = L'し'},
    KeyPlan{.name = "su", .letter = L'す'},
    KeyPlan{.name = "se", .letter = L'せ'},
    KeyPlan{.name = "so", .letter = L'そ'},
    KeyPlan{.name = "ta", .letter = L'た'},
    KeyPlan{.name = "ti", .letter = L'ち'},
    KeyPlan{.name = "tu", .letter = L'つ'},
    KeyPlan{.name = "te", .letter = L'て'},
    KeyPlan{.name = "to", .letter = L'と'},
    KeyPlan{.name = "na", .letter = L'な'},
    KeyPlan{.name = "ni", .letter = L'に'},
    KeyPlan{.name = "nu", .letter = L'ぬ'},
    KeyPlan{.name = "ne", .letter = L'ね'},
    KeyPlan{.name = "no", .letter = L'の'},
    KeyPlan{.name = "ha", .letter = L'は'},
    KeyPlan{.name = "hi", .letter = L'ひ'},
    KeyPlan{.name = "hu", .letter = L'ふ'},
    KeyPlan{.name = "he", .letter = L'へ'},
    KeyPlan{.name = "ho", .letter = L'ほ'},
    KeyPlan{.name = "ma", .letter = L'ま'},
    KeyPlan{.name = "mi", .letter = L'み'},
    KeyPlan{.name = "mu", .letter = L'む'},
    KeyPlan{.name = "me", .letter = L'め'},
    KeyPlan{.name = "mo", .letter = L'も'},
    KeyPlan{.name = "ya", .letter = L'や'},
    KeyPlan{.name = "yu", .letter = L'ゆ'},
    KeyPlan{.name = "yo", .letter = L'よ'},
    KeyPlan{.name = "ra", .letter = L'ら'},
    KeyPlan{.name = "ri", .letter = L'り'},
    KeyPlan{.name = "ru", .letter = L'る'},
    KeyPlan{.name = "re", .letter = L'れ'},
    KeyPlan{.name = "ro", .letter = L'ろ'},
    KeyPlan{.name = "wa", .letter = L'わ'},
    KeyPlan{.name = "wo", .letter = L'を'},
    KeyPlan{.name = "nn", .letter = L'ん'},
    KeyPlan{.name = "nobashibo", .letter = L'ー'},
    KeyPlan{.name = "space", .action = KeyAction::space},
    KeyPlan{.name = "kirikae", .action = KeyAction::switch_board},
    KeyPlan{.name = "delete", .action = KeyAction::erase},
    KeyPlan{.name = "dakuten", .action = KeyAction::voice},
    KeyPlan{.name = "handakuten", .action = KeyAction::half_voice},
    KeyPlan{.name = "henkan_small", .action = KeyAction::resize},
};

constexpr std::array latin_board{
    KeyPlan{.name = "a", .letter = L'A'},
    KeyPlan{.name = "b", .letter = L'B'},
    KeyPlan{.name = "c", .letter = L'C'},
    KeyPlan{.name = "d", .letter = L'D'},
    KeyPlan{.name = "e", .letter = L'E'},
    KeyPlan{.name = "f", .letter = L'F'},
    KeyPlan{.name = "g", .letter = L'G'},
    KeyPlan{.name = "h", .letter = L'H'},
    KeyPlan{.name = "i", .letter = L'I'},
    KeyPlan{.name = "j", .letter = L'J'},
    KeyPlan{.name = "k", .letter = L'K'},
    KeyPlan{.name = "l", .letter = L'L'},
    KeyPlan{.name = "m", .letter = L'M'},
    KeyPlan{.name = "n", .letter = L'N'},
    KeyPlan{.name = "o", .letter = L'O'},
    KeyPlan{.name = "p", .letter = L'P'},
    KeyPlan{.name = "q", .letter = L'Q'},
    KeyPlan{.name = "r", .letter = L'R'},
    KeyPlan{.name = "s", .letter = L'S'},
    KeyPlan{.name = "t", .letter = L'T'},
    KeyPlan{.name = "u", .letter = L'U'},
    KeyPlan{.name = "v", .letter = L'V'},
    KeyPlan{.name = "w", .letter = L'W'},
    KeyPlan{.name = "x", .letter = L'X'},
    KeyPlan{.name = "y", .letter = L'Y'},
    KeyPlan{.name = "z", .letter = L'Z'},
    KeyPlan{.name = "0", .letter = L'0'},
    KeyPlan{.name = "1", .letter = L'1'},
    KeyPlan{.name = "2", .letter = L'2'},
    KeyPlan{.name = "3", .letter = L'3'},
    KeyPlan{.name = "4", .letter = L'4'},
    KeyPlan{.name = "5", .letter = L'5'},
    KeyPlan{.name = "6", .letter = L'6'},
    KeyPlan{.name = "7", .letter = L'7'},
    KeyPlan{.name = "8", .letter = L'8'},
    KeyPlan{.name = "9", .letter = L'9'},
    KeyPlan{.name = "space", .action = KeyAction::space},
    KeyPlan{.name = "kirikae", .action = KeyAction::switch_board},
    KeyPlan{.name = "delete", .action = KeyAction::erase},
};

}

std::span<const KeyPlan> kana_keys()
{
    return kana_board;
}

std::span<const KeyPlan> latin_keys()
{
    return latin_board;
}

}
