#include "features/afp_layers.h"

#include "core/memory.h"
#include "features/afp_layer_layout.h"

#include <array>
#include <cstdint>

namespace dilemma::afp_layers {

namespace {

namespace module = afp_layer_layout::module;
namespace layer = afp_layer_layout::layer;

constexpr unsigned kind_shift = 27;
constexpr std::uint32_t kind_mask = 0xF;
constexpr std::uint32_t slot_mask = 0xFFFF;

}

std::uintptr_t layer_of(std::uintptr_t libafp, std::uint32_t id)
{
    const std::array<std::uintptr_t, 2> tables = module::layer_tables.get(libafp);
    const std::array<std::uint16_t, 2> sizes = module::layer_table_sizes.get(libafp);
    const std::uint32_t table = ((id >> kind_shift) & kind_mask) - 1;
    const std::uint32_t slot = id & slot_mask;
    if (table >= tables.size() || slot >= sizes.at(table)) {
        return 0;
    }
    const auto found = read<std::uintptr_t>(tables.at(table) + slot * sizeof(std::uintptr_t));
    const bool alive = found != 0 && layer::users.get(found) > 0 && layer::id.get(found) == id;
    return alive ? found : 0;
}

}
