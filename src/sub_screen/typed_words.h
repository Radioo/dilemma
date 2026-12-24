#pragma once

#include "sub_screen/keyboard_keys.h"

#include <string>

namespace dilemma::sub_screen {

class TypedWords {
public:
    void clear() { m_words.clear(); }
    bool press(const KeyPlan& key);

    [[nodiscard]] const std::wstring& words() const { return m_words; }
    [[nodiscard]] std::wstring shown() const;

private:
    bool type(wchar_t letter);
    bool erase();
    bool convert(KeyAction action);

    std::wstring m_words;
};

}
