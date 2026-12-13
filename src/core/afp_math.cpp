#include "core/afp_math.h"

#include <cstddef>

namespace dilemma::afp_math {

Matrix multiply(const Matrix& outer, const Matrix& inner)
{
    using namespace matrix_index;
    return {outer[a] * inner[a] + outer[c] * inner[b], outer[b] * inner[a] + outer[d] * inner[b],
        outer[a] * inner[c] + outer[c] * inner[d], outer[b] * inner[c] + outer[d] * inner[d],
        outer[a] * inner[tx] + outer[c] * inner[ty] + outer[tx],
        outer[b] * inner[tx] + outer[d] * inner[ty] + outer[ty]};
}

Matrix translation(float x, float y)
{
    return {1.0F, 0.0F, 0.0F, 1.0F, x, y};
}

Color compose(const Color& outer, const Color& inner)
{
    Color combined{};
    for (std::size_t c = 0; c < combined.multiply.size(); ++c) {
        combined.multiply[c] = outer.multiply[c] * inner.multiply[c];
        combined.add[c] = outer.multiply[c] * inner.add[c] + outer.add[c];
    }
    return combined;
}

}
