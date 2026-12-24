#include "sub_screen/typed_words.h"

#include "sub_screen/kana.h"

#include <cstddef>
#include <optional>

namespace dilemma::sub_screen {

namespace {

constexpr std::size_t most_letters = 16;
constexpr wchar_t space = L' ';
constexpr const wchar_t* wide_space = L"\u3000";
constexpr const wchar_t* spelled_vu = L"う\"";

std::optional<wchar_t> converted(KeyAction action, wchar_t letter)
{
    switch (action) {
    case KeyAction::voice:
        return voiced(letter);
    case KeyAction::half_voice:
        return half_voiced(letter);
    case KeyAction::resize:
        return resized(letter);
    default:
        return std::nullopt;
    }
}

}

bool TypedWords::type(wchar_t letter)
{
    if (m_words.size() >= most_letters) {
        return false;
    }
    m_words.push_back(letter);
    return true;
}

bool TypedWords::erase()
{
    if (m_words.empty()) {
        return false;
    }
    m_words.pop_back();
    return true;
}

bool TypedWords::convert(KeyAction action)
{
    const std::optional<wchar_t> letter = m_words.empty() ? std::nullopt : converted(action, m_words.back());
    if (letter) {
        m_words.back() = *letter;
    }
    return letter.has_value();
}

bool TypedWords::press(const KeyPlan& key)
{
    switch (key.action) {
    case KeyAction::type:
        return type(key.letter);
    case KeyAction::space:
        return !m_words.empty() && m_words.back() != space && type(space);
    case KeyAction::erase:
        return erase();
    case KeyAction::switch_board:
        return false;
    default:
        return convert(key.action);
    }
}

std::wstring TypedWords::shown() const
{
    std::wstring shown;
    for (const wchar_t letter : m_words) {
        if (letter == space) {
            shown += wide_space;
        } else if (letter == L'ヴ') {
            shown += spelled_vu;
        } else {
            shown += letter;
        }
    }
    return shown;
}

}
