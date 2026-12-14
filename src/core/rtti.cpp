#include "core/rtti.h"

#include "core/memory.h"

#include <algorithm>

namespace dilemma::rtti {

namespace {

constexpr std::uintptr_t pointer_size = sizeof(std::uint32_t);
constexpr Field<std::uint32_t> locator_hierarchy{16};
constexpr Field<std::uint32_t> hierarchy_base_count{8};
constexpr Field<std::uint32_t> hierarchy_base_classes{12};
constexpr Field<std::uint32_t> base_class_type{0};

}

bool derives_from(std::uintptr_t object, std::span<const std::uintptr_t> type_descriptors)
{
    const auto vtable = read<std::uintptr_t>(object);
    const auto locator = read<std::uintptr_t>(vtable - pointer_size);
    const std::uintptr_t hierarchy = locator_hierarchy.get(locator);
    const std::uintptr_t base_classes = hierarchy_base_classes.get(hierarchy);
    const std::uint32_t count = hierarchy_base_count.get(hierarchy);
    for (std::uint32_t i = 0; i < count; ++i) {
        const auto base_class = read<std::uintptr_t>(base_classes + i * pointer_size);
        const std::uintptr_t type = base_class_type.get(base_class);
        if (std::ranges::find(type_descriptors, type) != type_descriptors.end()) {
            return true;
        }
    }
    return false;
}

}
