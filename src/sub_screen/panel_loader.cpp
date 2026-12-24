#include "sub_screen/panel_loader.h"

#include "hook/game_log.h"
#include "sub_screen/panel_files.h"

#include <exception>
#include <format>
#include <iterator>
#include <thread>
#include <utility>
#include <vector>

namespace dilemma::sub_screen {

void PanelLoader::run(const Plan& plan)
{
    try {
        load(plan);
    } catch (const std::exception& error) {
        game_log::write(std::format("sub screen: stopped, {}", error.what()));
    }
}

void PanelLoader::load(const Plan& plan)
{
    AssetLibrary assets(plan.panel_tint);
    add_panel_files(assets, plan.graphics);
    hand_over(assets);
    for (const ImageFile& images : plan.images) {
        add_image_file(assets, images);
        hand_over(assets);
    }
    auto panel = std::make_unique<Panel>(plan, std::move(assets));
    const std::scoped_lock lock(m_mutex);
    m_panel = std::move(panel);
}

void PanelLoader::hand_over(AssetLibrary& assets)
{
    std::vector<TextureSheet> sheets = assets.take_new_sheets();
    std::unique_lock lock(m_mutex);
    m_sheets.insert(m_sheets.end(), std::make_move_iterator(sheets.begin()), std::make_move_iterator(sheets.end()));
    m_taken.wait(lock, [this] { return m_sheets.empty(); });
}

std::optional<TextureSheet> PanelLoader::next_sheet()
{
    std::optional<TextureSheet> sheet;
    {
        const std::scoped_lock lock(m_mutex);
        if (m_sheets.empty()) {
            return std::nullopt;
        }
        sheet = std::move(m_sheets.front());
        m_sheets.pop_front();
    }
    m_taken.notify_one();
    return sheet;
}

std::unique_ptr<Panel> PanelLoader::take_panel()
{
    const std::scoped_lock lock(m_mutex);
    return std::exchange(m_panel, nullptr);
}

std::shared_ptr<PanelLoader> start_loading(Plan plan)
{
    auto loader = std::make_shared<PanelLoader>();
    std::thread([plan = std::move(plan), loader] { loader->run(plan); }).detach();
    return loader;
}

}
