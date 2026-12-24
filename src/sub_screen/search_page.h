#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/badge_places.h"
#include "sub_screen/large_jacket.h"
#include "sub_screen/layer.h"
#include "sub_screen/list_scroll.h"
#include "sub_screen/picture.h"
#include "sub_screen/request.h"
#include "sub_screen/scroll_bar.h"
#include "sub_screen/search_keyboard.h"
#include "sub_screen/song.h"
#include "sub_screen/text.h"
#include "sub_screen/touch_button.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

struct SongChoice {
    PlayableCharts playable;
    std::size_t difficulty = 0;

    bool operator==(const SongChoice&) const = default;
};

class SearchPage {
public:
    SearchPage(AssetLibrary& assets, Songs songs, TextSource& texts);

    void open(const SongChoice& choice, Requests& requests);
    void close(Requests& requests);
    void update(Contacts contacts, const SongChoice& choice, Requests& requests);
    void draw(DrawList& list, TextSource& texts);

    [[nodiscard]] bool closed() const { return m_layer.closed() && m_keyboard.closed(); }
    [[nodiscard]] bool ready() const { return m_layer.ready() && m_keyboard.ready(); }

private:
    struct Name {
        std::string image;
        std::wstring words;
    };

    struct NameRoom {
        PictureRoom room;
        int letter_size = 0;
        float lift = 0.0F;
    };

    struct LevelRoom {
        BadgeArea area;
        PictureRoom badge;
        float slot_scale = 1.0F;
    };

    void take_songs(const SongChoice& choice);
    void follow(const SongChoice& choice);
    void search();
    void update_touches(Contacts contacts);
    void update_list(Contacts contacts);
    void let_go();
    void move_list(int last);
    void scroll();
    void take_choice(Requests& requests);
    void light_rows();
    void show_rows();
    void show_row(std::size_t row);
    void show_levels(const std::string& group, const Song& song, const LevelRoom& levels);
    void show_chosen();
    void show_image(const std::string& path, const std::string& image, const PictureRoom& room);
    void show_name(const std::string& path, const Name& name, const NameRoom& room);

    AssetLibrary* m_assets;
    TextSource* m_texts;
    Songs m_every_song;
    Songs m_songs;
    Layer m_layer;
    SearchKeyboard m_keyboard;
    LargeJacket m_large_jacket;
    ScrollBar m_bar;
    ListScroll m_scroll;
    TouchArea m_list;
    std::vector<TouchButton> m_rows;
    SongChoice m_choice;
    std::vector<std::size_t> m_found;
    std::size_t m_first_row = 0;
    std::optional<std::size_t> m_selected_row;
    const Song* m_chosen = nullptr;
};

}
