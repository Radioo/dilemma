#pragma once

#include "sub_screen/display.h"
#include "sub_screen/panel.h"
#include "sub_screen/panel_loader.h"
#include "sub_screen/quad_renderer.h"
#include "sub_screen/request.h"
#include "sub_screen/sub_screen.h"

#include <memory>

namespace dilemma::sub_screen {

class Session {
public:
    Session(IDirect3DDevice9* device, std::unique_ptr<Display> display, std::shared_ptr<PanelLoader> loader);

    [[nodiscard]] Requests update(const GameState& state, int updates);
    void draw();
    void present() const { m_display->present(); }

private:
    void load_next_part();

    std::unique_ptr<Display> m_display;
    std::shared_ptr<PanelLoader> m_loader;
    QuadRenderer m_renderer;
    std::unique_ptr<Panel> m_panel;
};

}
