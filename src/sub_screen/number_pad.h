#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/layer.h"
#include "sub_screen/request.h"
#include "sub_screen/touch_button.h"

#include <random>
#include <vector>

namespace dilemma::sub_screen {

inline constexpr int double_zero_key = 10;
inline constexpr int erase_key = 12;

enum class PadUse {
    opened_by_hand,
    pin
};

class NumberPad {
public:
    NumberPad(AssetLibrary& assets, unsigned seed);

    void open(PadUse use);
    void close(Requests& requests);
    void update(Contacts contacts, Requests& requests);
    void draw(DrawList& list) const { m_layer.draw(list); }

    [[nodiscard]] bool wanted() const { return m_layer.wanted(); }
    [[nodiscard]] bool closed() const { return m_layer.closed(); }
    [[nodiscard]] bool covers(Contacts contacts);

private:
    struct Key {
        TouchButton button;
        int number = 0;
    };

    void place_keys();
    void add_key(int place, int number);
    void update_buttons(Contacts contacts, Requests& requests);
    [[nodiscard]] std::size_t random_layout();

    AssetLibrary* m_assets;
    Layer m_layer;
    std::mt19937 m_random;
    std::size_t m_layout = 0;
    std::vector<Key> m_keys;
    TouchButton m_erase{"tenkey_delete_usr"};
    TouchButton m_put_away{"tenkey_strage_usr"};
};

}
