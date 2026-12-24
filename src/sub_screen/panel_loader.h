#pragma once

#include "sub_screen/panel.h"
#include "sub_screen/texture_sheet.h"

#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>

namespace dilemma::sub_screen {

class PanelLoader {
public:
    void run(const Plan& plan);

    [[nodiscard]] std::optional<TextureSheet> next_sheet();
    [[nodiscard]] std::unique_ptr<Panel> take_panel();

private:
    void load(const Plan& plan);
    void hand_over(AssetLibrary& assets);

    std::mutex m_mutex;
    std::condition_variable m_taken;
    std::deque<TextureSheet> m_sheets;
    std::unique_ptr<Panel> m_panel;
};

[[nodiscard]] std::shared_ptr<PanelLoader> start_loading(Plan plan);

}
