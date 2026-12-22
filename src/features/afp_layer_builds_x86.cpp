#include "features/afp_layer_builds.h"

#include "features/afp_layer_layout.h"

#include <array>
#include <span>

namespace dilemma::afp_layer_builds {

namespace {

namespace code = afp_layer_layout::code;

constexpr std::array builds{
    LayerBuild{.timestamp = 0x521C3AAD,
        .clip_lookup{code::clip_lookup},
        .stream_data{code::stream_data},
        .tag_character_id{code::tag_character_id},
        .layer_draw{0x15CB0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
        .object_create{0xEBF60, {0x56, 0x57, 0x53, 0x55, 0x83}},
        .clip_write{0x36C3E, {0x8B, 0x54, 0x24, 0x14, 0x81}},
        .pose_query{.layer_entered{0x34A2E, {0x8B, 0x54, 0x24, 0x14, 0x81}},
            .mode_on_stack = 0x14,
            .clip_register = afp_pose_reads::ClipRegister::ebp,
            .answered{0x34A8B, {0x83, 0xC4, 0x04, 0x8B, 0xC5}},
            .current_layer{0x1C5354},
            .bounds_cache{{.changes_seen{0xF0}, .changes{0x1C531E}}}},
        .layer_tables{0x1C5308},
        .layer_table_sizes{0x1C5310}},
    LayerBuild{.timestamp = 0x5359E35C,
        .clip_lookup{0xFC800, {0x8B, 0x54, 0x24, 0x04, 0x8B}},
        .stream_data{0x5C90, {0x8B, 0x44, 0x24, 0x04, 0x8B}},
        .tag_character_id{0x479F0, {0x56, 0x8B, 0x74, 0x24, 0x08}},
        .layer_draw{0x183D0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
        .object_create{0xFC530, {0x56, 0x57, 0x53, 0x55, 0x83}},
        .clip_write{0x3C811, {0x8B, 0x54, 0x24, 0x14, 0x81}},
        .pose_query{.layer_entered{0x3A1C1, {0x8B, 0x54, 0x24, 0x14, 0x81}},
            .mode_on_stack = 0x14,
            .clip_register = afp_pose_reads::ClipRegister::ebx,
            .answered{0x3A228, {0x83, 0xC4, 0x04, 0x8B, 0xC3}},
            .current_layer{0x1FE414},
            .bounds_cache{{.changes_seen{0xF0}, .changes{0x1FE3DE}}}},
        .layer_tables{0x1FE3C8},
        .layer_table_sizes{0x1FE3D0}},
};

}

std::span<const LayerBuild> known_builds()
{
    return builds;
}

}
