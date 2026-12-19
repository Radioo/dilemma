#pragma once

#include "core/memory.h"

#include <cstddef>
#include <cstdint>
#include <span>

namespace dilemma::gravity_wars {

struct FieldPose {
    std::uintptr_t object = 0;
    Field<float> field{0};
    float halfway = 0.0F;
    float shown = 0.0F;
};

inline void write_poses(std::span<const FieldPose> poses, float FieldPose::* value)
{
    for (const FieldPose& pose : poses) {
        if (pose.object != 0) {
            pose.field.set(pose.object, pose.*value);
        }
    }
}

template <typename Holder> void forget_objects_in(std::span<Holder> holders, std::uintptr_t block, std::size_t size)
{
    for (Holder& holder : holders) {
        if (holder.object - block < size) {
            holder.object = 0;
        }
    }
}

}
