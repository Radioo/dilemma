#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/keyboard_keys.h"
#include "sub_screen/layer.h"
#include "sub_screen/request.h"
#include "sub_screen/text.h"
#include "sub_screen/touch_button.h"
#include "sub_screen/typed_words.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

class SearchKeyboard {
public:
    explicit SearchKeyboard(AssetLibrary& assets);

    void open();
    void close() { m_layer.close(); }
    void update(Contacts contacts, Requests& requests);
    void draw(DrawList& list, TextSource& texts, std::size_t songs_found);

    [[nodiscard]] bool covers(const Point& point);
    [[nodiscard]] bool changed() const { return m_changed; }
    [[nodiscard]] bool hidden() const { return m_hidden; }
    [[nodiscard]] const std::wstring& words() const { return m_typed.words(); }
    [[nodiscard]] bool closed() const { return m_layer.closed(); }
    [[nodiscard]] bool ready() const { return m_layer.ready(); }

private:
    struct Key {
        KeyPlan plan;
        TouchButton button;
    };

    struct Board {
        const char* path = nullptr;
        std::vector<Key> keys;
    };

    void update_keys(Contacts contacts, Requests& requests);
    void press(const KeyPlan& plan, Requests& requests);
    void update_hiding(Contacts contacts, Requests& requests);
    void show_board();
    [[nodiscard]] std::optional<Box> hide_button();

    Layer m_layer;
    std::array<Board, 2> m_boards;
    std::size_t m_board = 0;
    TouchButton m_hide;
    TouchButton m_input;
    TypedWords m_typed;
    bool m_changed = false;
    bool m_hidden = false;
};

}
