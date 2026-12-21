#include "core/ring_view.h"

namespace dilemma {

std::size_t view_showing(std::size_t row, std::size_t view, std::size_t rows, std::size_t shown_rows)
{
    if (rows == 0 || shown_rows == 0) {
        return view;
    }
    const std::size_t below_view = (row + rows - view) % rows;
    if (below_view < shown_rows) {
        return view;
    }
    const std::size_t scroll_up = (view + rows - row) % rows;
    const std::size_t scroll_down = below_view - (shown_rows - 1);
    if (scroll_up <= scroll_down) {
        return row;
    }
    return (row + rows - (shown_rows - 1)) % rows;
}

}
