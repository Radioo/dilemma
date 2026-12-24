#pragma once

#include "sub_screen/byte_view.h"
#include "sub_screen/movie.h"

#include <string>
#include <vector>

namespace dilemma::sub_screen {

[[nodiscard]] Commands read_script(ByteView code, const std::vector<std::string>& strings);

}
