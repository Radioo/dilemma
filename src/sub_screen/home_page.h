#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/layer.h"
#include "sub_screen/touch_button.h"

namespace dilemma::sub_screen {

enum class HomeChoice {
    none,
    options,
    search
};

class HomePage {
public:
    explicit HomePage(AssetLibrary& assets);

    void open();
    void close() { m_layer.close(); }
    [[nodiscard]] HomeChoice update(Contacts contacts);
    void draw(DrawList& list) const { m_layer.draw(list); }

    [[nodiscard]] bool closed() const { return m_layer.closed(); }
    [[nodiscard]] bool ready() const { return m_layer.ready(); }

private:
    Layer m_layer;
    TouchButton m_options{"option_usr"};
    TouchButton m_search{"music_select_usr"};
};

}
