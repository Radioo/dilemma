#pragma once

#include "core/memory.h"
#include "features/afp_halfway.h"

#include <cstdint>
#include <optional>

namespace dilemma::afp_pose_reads {

using UpdateCount = std::uint64_t (*)();

struct BoundsCache {
    Field<std::uint16_t> changes_seen;
    Field<std::uint16_t> changes;
};

struct Query {
    CodeSite layer_entered{};
    std::uintptr_t mode_on_stack = 0;
    CodeSite answered{};
    Field<std::uintptr_t> current_layer{};
    std::optional<BoundsCache> bounds_cache;
};

[[nodiscard]] bool install(
    std::uintptr_t libafp, const Query& query, afp_halfway::HalfwayPoses& poses, UpdateCount updates);

}
