#pragma once

#include "core/clip_follow.h"

#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::clip_sprites {

namespace mode {
inline constexpr std::uint32_t scale = 0x1003;
inline constexpr std::uint32_t global_position = 0x1008;
inline constexpr std::uint32_t global_color = 0x100A;
inline constexpr std::uint32_t global_scale = 0x100D;
inline constexpr std::uint32_t anchor = 0x101B;
}

using GetParam = int(__cdecl*)(std::uint32_t clip, std::uint32_t mode, void* out);
using SetParam = int(__cdecl*)(std::uint32_t clip, std::uint32_t mode, const void* value);
using NextClip = int(__cdecl*)(int clip, int direction);
using SetLayerValues = int(__cdecl*)(std::uint32_t layer, const float* values);
using SetLayerColor = int(__cdecl*)(std::uint32_t layer, float red, float green, float blue, float alpha);

struct Afp {
    std::uintptr_t base = 0;
    GetParam get_param = nullptr;
    SetParam set_param = nullptr;
    NextClip next_clip = nullptr;
    SetLayerValues set_position = nullptr;
    SetLayerColor set_color = nullptr;
};

struct Sprite {
    std::uint32_t layer = 0;
    std::uint32_t clip = 0;
    std::uint32_t followed_clip = 0;
    std::array<int, 2> offset{};
    bool restyled_after = false;
    bool keeps_shape = false;
};

template <typename T> [[nodiscard]] std::optional<T> param(const Afp& afp, std::uint32_t clip, std::uint32_t what)
{
    T value{};
    return afp.get_param(clip, what, &value) == 0 ? std::optional{value} : std::nullopt;
}

[[nodiscard]] bool install(const Afp& afp);
[[nodiscard]] std::optional<clip_follow::Placement> pose_of(std::uint32_t clip);
void start_frame();
void record(const Sprite& sprite);
void frame_moved();
void show_half_a_frame_ahead();

}
