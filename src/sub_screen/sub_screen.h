#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/common_frame.h"
#include "sub_screen/home_page.h"
#include "sub_screen/layer.h"
#include "sub_screen/number_pad.h"
#include "sub_screen/options_page.h"
#include "sub_screen/request.h"
#include "sub_screen/search_page.h"
#include "sub_screen/settings.h"
#include "sub_screen/song.h"
#include "sub_screen/text.h"
#include "sub_screen/touch_effects.h"

#include <optional>

namespace dilemma::sub_screen {

enum class Scene {
    title,
    waiting,
    pin,
    music_select,
    song
};

struct GameState {
    Scene scene = Scene::waiting;
    std::optional<int> seconds_left;
    Settings settings;
    SongChoice songs;

    bool operator==(const GameState&) const = default;
};

class SubScreen {
public:
    SubScreen(AssetLibrary& assets, Songs songs, TextSource& texts, unsigned seed);

    void update(const GameState& state, Contacts contacts, Requests& requests);
    void draw(DrawList& list, TextSource& texts);

private:
    enum class Page {
        home,
        options,
        search
    };

    [[nodiscard]] static Page page_of(Tab tab);
    void start_scene(const GameState& state, Requests& requests);
    void leave_scene(Requests& requests);
    [[nodiscard]] bool left_scene() const;
    void open_page(Page page, const GameState& state, Requests& requests);
    void close_page(Requests& requests);
    [[nodiscard]] bool page_closed() const;
    [[nodiscard]] bool page_ready() const;
    void ask_for_page(Page page, Requests& requests);
    void turn_page(const GameState& state, Requests& requests);
    void update_frame(const GameState& state, Contacts contacts, Requests& requests);
    void update_pages(const GameState& state, Contacts contacts, Requests& requests);

    Layer m_title;
    Layer m_background;
    CommonFrame m_frame;
    NumberPad m_pad;
    HomePage m_home;
    OptionsPage m_options;
    SearchPage m_search;
    TouchEffects m_effects;
    std::optional<Scene> m_scene;
    bool m_leaving = false;
    Page m_page = Page::home;
    std::optional<Page> m_next_page;
};

}
