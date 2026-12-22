#include "features/afp_layer_builds.h"

#include "hook/build.h"

#include <cstdint>

namespace dilemma::afp_layer_builds {

const LayerBuild* build_of(std::uintptr_t libafp)
{
    const std::uint32_t timestamp = time_date_stamp(libafp);
    for (const LayerBuild& known : known_builds()) {
        if (known.timestamp == timestamp) {
            return &known;
        }
    }
    return nullptr;
}

}
