#include "core/clip_handles.h"

#include <cstring>

namespace dilemma {

namespace {

constexpr std::int32_t no_clip = -18;

}

void ClipHandles::empty(std::uintptr_t handles, std::uint32_t first, std::uint32_t end) const
{
    for (std::uint32_t i = first; i < end; ++i) {
        const std::uintptr_t handle = handles + i * size;
        std::memset(pointer_at(handle), 0, size);
        clip.set(handle, no_clip);
    }
}

}
