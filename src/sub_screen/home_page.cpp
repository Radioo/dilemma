#include "sub_screen/home_page.h"

namespace dilemma::sub_screen {

HomePage::HomePage(AssetLibrary& assets) : m_layer(assets.required_animation("page_home"), Entrance::faded)
{
}

void HomePage::open()
{
    m_options.reset();
    m_search.reset();
    m_layer.open();
}

HomeChoice HomePage::update(Contacts contacts)
{
    HomeChoice choice = HomeChoice::none;
    if (m_layer.wanted()) {
        m_options.update(m_layer.clip(), contacts);
        m_search.update(m_layer.clip(), contacts);
        if (m_options.clicked()) {
            choice = HomeChoice::options;
        } else if (m_search.clicked()) {
            choice = HomeChoice::search;
        }
    }
    m_layer.update();
    return choice;
}

}
