#pragma once

#include "core/clip_follow.h"
#include "core/memory.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>

namespace dilemma::placing_steps {

constexpr std::size_t placed_words = 0x19;
using PlacedWords = std::array<std::uint32_t, placed_words>;
using WordKinds = std::array<clip_follow::WordKind, placed_words>;

struct KindRange {
    std::size_t first;
    std::size_t count;
    clip_follow::WordKind kind;
};

constexpr WordKinds with(WordKinds kinds, const KindRange& range)
{
    std::ranges::fill(std::span{kinds}.subspan(range.first, range.count), range.kind);
    return kinds;
}

template <std::size_t Count> constexpr WordKinds kinds_of(const std::array<KindRange, Count>& ranges)
{
    WordKinds kinds{};
    for (const KindRange& range : ranges) {
        kinds = with(kinds, range);
    }
    return kinds;
}

constexpr WordKinds font_kinds = kinds_of(std::array{
    KindRange{0, 2, clip_follow::WordKind::whole_real},
    KindRange{4, 3, clip_follow::WordKind::real},
    KindRange{8, 4, clip_follow::WordKind::real},
    KindRange{16, 1, clip_follow::WordKind::kept},
    KindRange{18, 4, clip_follow::WordKind::kept},
    KindRange{22, 1, clip_follow::WordKind::kept},
});
constexpr KindRange own_font_color{8, 3, clip_follow::WordKind::not_placed};
constexpr WordKinds text_kinds = kinds_of(std::array{
    KindRange{0, 2, clip_follow::WordKind::whole},
    KindRange{5, 1, clip_follow::WordKind::real},
    KindRange{8, 1, clip_follow::WordKind::real},
});
constexpr KindRange own_text_width_limit{8, 1, clip_follow::WordKind::not_placed};

struct Step {
    std::uintptr_t object = 0;
    std::function<void()> place;
    Field<PlacedWords> placed{0};
    const WordKinds* kinds = nullptr;
};

void start_frame();
void record(const Step& step);
void frame_placed(std::uintptr_t object);
void motion_placed(std::uintptr_t object);
void forget_freed(std::uintptr_t block, std::size_t size);
void frame_displayed();
void show_half_a_frame_ahead();
void show_frame_again();

}
