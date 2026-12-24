#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma {

struct ClipHandles {
    std::uintptr_t size;
    Field<std::int32_t> clip;

    void empty(std::uintptr_t handles, std::uint32_t first, std::uint32_t end) const;
};

}
