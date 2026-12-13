#include "core/cut_rects.h"

#include <algorithm>
#include <iterator>

namespace dilemma {

namespace {

bool covers_band(const CutRect& hole, int top, int bottom)
{
    return hole.y <= top && hole.y + hole.height >= bottom;
}

std::vector<int> band_edges(int height, std::span<const CutRect> holes)
{
    std::vector<int> rows{0, height};
    for (const CutRect& hole : holes) {
        rows.push_back(std::clamp(hole.y, 0, height));
        rows.push_back(std::clamp(hole.y + hole.height, 0, height));
    }
    std::ranges::sort(rows);
    rows.erase(std::ranges::unique(rows).begin(), rows.end());
    return rows;
}

std::vector<CutRect> cuts_in_band(std::span<const CutRect> holes, int top, int bottom)
{
    std::vector<CutRect> cuts;
    std::ranges::copy_if(
        holes, std::back_inserter(cuts), [&](const CutRect& hole) { return covers_band(hole, top, bottom); });
    std::ranges::sort(cuts, {}, &CutRect::x);
    return cuts;
}

struct Band {
    int top;
    int bottom;
};

void add_band_pieces(std::vector<CutRect>& pieces, int width, Band band, std::span<const CutRect> cuts)
{
    const int height = band.bottom - band.top;
    int left = 0;
    for (const CutRect& cut : cuts) {
        const int cut_left = std::clamp(cut.x, 0, width);
        if (cut_left > left) {
            pieces.push_back({left, band.top, cut_left - left, height});
        }
        left = std::max(left, std::clamp(cut.x + cut.width, 0, width));
    }
    if (left < width) {
        pieces.push_back({left, band.top, width - left, height});
    }
}

}

std::vector<CutRect> rects_around(int width, int height, std::span<const CutRect> holes)
{
    const std::vector<int> rows = band_edges(height, holes);
    std::vector<CutRect> pieces;
    for (std::size_t band = 0; band + 1 < rows.size(); ++band) {
        const Band edges{rows[band], rows[band + 1]};
        add_band_pieces(pieces, width, edges, cuts_in_band(holes, edges.top, edges.bottom));
    }
    return pieces;
}

}
