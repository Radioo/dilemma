#include "sub_screen/sub_screen.h"

#include <array>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::array music_select_tabs{Tab::home, Tab::options, Tab::search};
constexpr std::array song_tabs{Tab::options};

bool shows_frame(Scene scene)
{
    return scene == Scene::music_select || scene == Scene::song;
}

}

SubScreen::SubScreen(AssetLibrary& assets, Songs songs, TextSource& texts, unsigned seed)
    : m_title(assets.required_animation("bg_title"), Entrance::played),
      m_background(assets.required_animation("bg"), Entrance::at_once), m_frame(assets), m_pad(assets, seed),
      m_home(assets), m_options(assets), m_search(assets, std::move(songs), texts),
      m_effects(assets.required_animation("touch_effect"))
{
}

SubScreen::Page SubScreen::page_of(Tab tab)
{
    switch (tab) {
    case Tab::options:
        return Page::options;
    case Tab::search:
        return Page::search;
    default:
        return Page::home;
    }
}

void SubScreen::start_scene(const GameState& state, Requests& requests)
{
    const Scene scene = state.scene;
    m_scene = scene;
    m_leaving = false;
    m_next_page.reset();
    m_effects.restart(scene != Scene::pin);
    if (scene == Scene::title) {
        m_title.open();
        return;
    }
    m_background.open();
    if (scene == Scene::pin) {
        m_pad.open(PadUse::pin);
    } else if (shows_frame(scene)) {
        const bool song = scene == Scene::song;
        open_page(song ? Page::options : Page::home, state, requests);
        m_frame.open(song ? std::span<const Tab>(song_tabs) : std::span<const Tab>(music_select_tabs),
            song ? Tab::options : Tab::home);
    }
}

void SubScreen::leave_scene(Requests& requests)
{
    m_leaving = true;
    m_title.close();
    if (m_scene != Scene::waiting) {
        m_background.close();
    }
    m_pad.close(requests);
    m_frame.close();
    close_page(requests);
}

bool SubScreen::left_scene() const
{
    return m_title.closed() && m_pad.closed() && m_frame.closed() && page_closed();
}

void SubScreen::open_page(Page page, const GameState& state, Requests& requests)
{
    m_page = page;
    switch (page) {
    case Page::home:
        m_home.open();
        m_frame.set_current(Tab::home);
        break;
    case Page::options:
        m_options.open(state.settings, requests);
        m_frame.set_current(Tab::options);
        break;
    case Page::search:
        m_search.open(state.songs, requests);
        m_frame.set_current(Tab::search);
        break;
    }
}

void SubScreen::close_page(Requests& requests)
{
    m_home.close();
    m_options.close(requests);
    m_search.close(requests);
}

bool SubScreen::page_closed() const
{
    return m_home.closed() && m_options.closed() && m_search.closed();
}

bool SubScreen::page_ready() const
{
    switch (m_page) {
    case Page::options:
        return m_options.ready();
    case Page::search:
        return m_search.ready();
    case Page::home:
        break;
    }
    return m_home.ready();
}

void SubScreen::ask_for_page(Page page, Requests& requests)
{
    if (!m_leaving && !m_next_page && page != m_page && m_frame.ready() && page_ready()) {
        m_next_page = page;
        close_page(requests);
    }
}

void SubScreen::turn_page(const GameState& state, Requests& requests)
{
    if (m_next_page && page_closed()) {
        open_page(*m_next_page, state, requests);
        m_next_page.reset();
    }
}

void SubScreen::update_frame(const GameState& state, Contacts contacts, Requests& requests)
{
    const FrameTouches touches = m_frame.update(contacts, state.seconds_left);
    if (m_leaving || m_scene == Scene::pin) {
        return;
    }
    if (touches.pad) {
        if (m_pad.wanted()) {
            m_pad.close(requests);
        } else {
            m_pad.open(PadUse::opened_by_hand);
            requests.emplace_back(Cue::pad_open);
        }
    }
    if (touches.tab) {
        ask_for_page(page_of(*touches.tab), requests);
    }
}

void SubScreen::update_pages(const GameState& state, Contacts contacts, Requests& requests)
{
    const HomeChoice choice = m_home.update(contacts);
    m_options.update(contacts, state.settings, requests);
    m_search.update(contacts, state.songs, requests);
    if (choice != HomeChoice::none) {
        ask_for_page(choice == HomeChoice::options ? Page::options : Page::search, requests);
    }
}

void SubScreen::update(const GameState& state, Contacts contacts, Requests& requests)
{
    if (!m_scene || (m_leaving && left_scene())) {
        start_scene(state, requests);
    } else if (!m_leaving && *m_scene != state.scene) {
        leave_scene(requests);
    } else if (!m_leaving) {
        turn_page(state, requests);
    }
    m_title.update();
    m_background.update();
    const Contacts under_pad = m_pad.covers(contacts) ? Contacts{} : contacts;
    m_pad.update(contacts, requests);
    update_frame(state, under_pad, requests);
    update_pages(state, under_pad, requests);
    m_effects.update(contacts);
}

void SubScreen::draw(DrawList& list, TextSource& texts)
{
    m_background.draw(list);
    m_title.draw(list);
    m_home.draw(list);
    m_options.draw(list, texts);
    m_search.draw(list, texts);
    m_frame.draw(list);
    m_pad.draw(list);
    m_effects.draw(list);
}

}
