#pragma once

#include "core/memory.h"
#include "features/afp_pose_reads.h"

#include <array>
#include <cstdint>
#include <span>

namespace dilemma::afp_layer_builds {

struct LayerBuild {
    std::uint32_t timestamp = 0;
    CodeSite clip_lookup{};
    CodeSite stream_data{};
    CodeSite tag_character_id{};
    CodeSite layer_draw{};
    CodeSite object_create{};
    CodeSite clip_write{};
    afp_pose_reads::Query pose_query;
    Field<std::array<std::uintptr_t, 2>> layer_tables{};
    Field<std::array<std::uint16_t, 2>> layer_table_sizes{};
};

[[nodiscard]] std::span<const LayerBuild> known_builds();
[[nodiscard]] const LayerBuild* build_of(std::uintptr_t libafp);

}
