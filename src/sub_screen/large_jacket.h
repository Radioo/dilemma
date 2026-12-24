#pragma once

#include "core/latest_job.h"
#include "sub_screen/asset_library.h"

#include <memory>
#include <string>

namespace dilemma::sub_screen {

inline constexpr const char* large_jacket_image = "large_jacket";
inline constexpr const char* blank_jacket_image = "blank_jacket";

class LargeJacket {
public:
    LargeJacket();

    void choose(const std::string& file);
    [[nodiscard]] bool arrives(AssetLibrary& assets);
    [[nodiscard]] std::string shown_image(const std::string& small_jacket) const;

private:
    using Job = LatestJob<TextureSheets>;

    std::shared_ptr<Job> m_job = std::make_shared<Job>();
    std::string m_wanted;
    std::string m_loaded;
    std::string m_unreadable;
};

}
