#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/mesh_shape.h"

#include <string_view>

namespace dilemma::sub_screen {

[[nodiscard]] Box centered_tab_words(std::string_view image, Box place);
void dress_panel_pieces(AssetLibrary& assets, Replacement logo);

}
