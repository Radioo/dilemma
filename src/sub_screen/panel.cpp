#include "sub_screen/panel.h"

#include "sub_screen/panel_files.h"

#include <random>
#include <utility>

namespace dilemma::sub_screen {

Panel::Panel(const Plan& plan, AssetLibrary assets)
    : m_assets(std::move(assets)), m_glyphs(m_assets, panel_fonts(plan.graphics), panel_letters(plan.graphics)),
      m_screen(m_assets, plan.dress_and_list_songs(m_assets), m_glyphs, std::random_device{}())
{
}

void Panel::update(const GameState& state, Contacts contacts, Requests& requests)
{
    m_screen.update(state, contacts, requests);
}

void Panel::draw(QuadRenderer& renderer, IDirect3DSurface9* target)
{
    DrawList list;
    m_screen.draw(list, m_glyphs);
    for (const TextureSheet& sheet : m_assets.take_new_sheets()) {
        renderer.add_sheet(sheet);
    }
    for (const ChangedSheet& changed : m_assets.take_changed_sheets()) {
        renderer.change_sheet(changed.place, changed.sheet);
    }
    renderer.draw(list, target);
}

}
