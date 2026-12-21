#pragma once

#include <cstddef>

namespace dilemma {

[[nodiscard]] std::size_t view_showing(std::size_t row, std::size_t view, std::size_t rows, std::size_t shown_rows);

}
