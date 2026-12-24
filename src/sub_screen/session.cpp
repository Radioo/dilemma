#include "sub_screen/session.h"

#include "sub_screen/main_screen_touch.h"
#include "sub_screen/movie_clip.h"

#include <optional>
#include <utility>

namespace dilemma::sub_screen {

Session::Session(IDirect3DDevice9* device, std::unique_ptr<Display> display, std::shared_ptr<PanelLoader> loader)
    : m_display(std::move(display)), m_loader(std::move(loader)), m_renderer(device)
{
    main_screen_touch::listen(m_display->main_window(), m_display->window().contacts());
}

Requests Session::update(const GameState& state, int updates)
{
    Window& window = m_display->window();
    window.handle_messages();
    Requests requests;
    for (int update = 0; m_panel && update < updates; ++update) {
        m_panel->update(state, window.contacts().take(), requests);
    }
    return requests;
}

void Session::load_next_part()
{
    if (const std::optional<TextureSheet> sheet = m_loader->next_sheet()) {
        m_renderer.add_sheet(*sheet);
        return;
    }
    m_panel = m_loader->take_panel();
}

void Session::draw()
{
    if (m_panel) {
        m_panel->draw(m_renderer, m_display->picture());
        return;
    }
    load_next_part();
    m_renderer.draw(DrawList{}, m_display->picture());
}

}
