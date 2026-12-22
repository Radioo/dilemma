#include "features/afp_layers.h"

#include "core/memory.h"
#include "features/afp_layer_builds.h"
#include "features/afp_layer_layout.h"

#include <array>
#include <cstdint>

namespace dilemma::afp_layers {

namespace {

namespace layer = afp_layer_layout::layer;

}

std::uintptr_t layer_of(std::uintptr_t libafp, std::uint32_t id)
{
    const afp_layer_builds::LayerBuild* const build = afp_layer_builds::build_of(libafp);
    if (build == nullptr) {
        return 0;
    }
    const std::array<std::uintptr_t, 2> tables = build->layer_tables.get(libafp);
    const std::array<std::uint16_t, 2> sizes = build->layer_table_sizes.get(libafp);
    const std::uint32_t table = ((id >> layer::id_table_shift) & layer::id_table_mask) - 1;
    const std::uint32_t slot = id & layer::id_slot_mask;
    if (table >= tables.size() || slot >= sizes.at(table)) {
        return 0;
    }
    const auto found = read<std::uintptr_t>(tables.at(table) + slot * sizeof(std::uintptr_t));
    const bool alive = found != 0 && layer::users.get(found) > 0 && layer::id.get(found) == id;
    return alive ? found : 0;
}

}
