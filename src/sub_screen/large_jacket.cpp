#include "sub_screen/large_jacket.h"

#include "hook/game_log.h"
#include "sub_screen/image_file.h"

#include <exception>
#include <format>
#include <optional>
#include <thread>
#include <utility>

namespace dilemma::sub_screen {

namespace {

TextureSheets read_or_nothing(const std::string& file)
{
    try {
        return read_image_file(file);
    } catch (const std::exception& error) {
        game_log::write(std::format("sub screen: no large jacket, {}", error.what()));
        return {};
    }
}

}

LargeJacket::LargeJacket()
{
    std::thread([job = m_job] {
        while (true) {
            const std::string file = job->wait_for_job();
            job->finish(file, read_or_nothing(file));
        }
    }).detach();
}

void LargeJacket::choose(const std::string& file)
{
    m_wanted = file;
    if (!file.empty() && file != m_loaded && file != m_unreadable) {
        m_job->ask(file);
    }
}

bool LargeJacket::arrives(AssetLibrary& assets)
{
    std::optional<TextureSheets> textures = m_job->take(m_wanted);
    if (!textures) {
        return false;
    }
    if (textures->images.empty()) {
        m_unreadable = m_wanted;
        return true;
    }
    assets.set_image(large_jacket_image, std::move(textures->sheets.front()), textures->images.begin()->second.area);
    m_loaded = m_wanted;
    return true;
}

std::string LargeJacket::shown_image(const std::string& small_jacket) const
{
    if (m_wanted.empty() || m_wanted == m_unreadable) {
        return small_jacket;
    }
    return m_loaded.empty() ? blank_jacket_image : large_jacket_image;
}

}
