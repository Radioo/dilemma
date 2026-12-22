#pragma once

#include "features/afp_layer_builds.h"

#include <cstdint>

namespace dilemma::afp_layer_hooks {

struct Callbacks {
    void (*object_created)(std::uintptr_t object);
    bool (*before_draw)(std::uintptr_t layer);
    void (*after_draw)();
};

[[nodiscard]] bool install(
    std::uintptr_t libafp, const afp_layer_builds::LayerBuild& build, const Callbacks& callbacks);

}
