#pragma once

#include "hook/game_module.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::avs {

using ThreadMain = int (*)(void*);
using ThreadCreate = game::Global<int (*)(ThreadMain, void*, std::uint32_t, std::uint32_t)>;

struct FileCalls {
    game::Global<int (*)(const char*, int, int)> open;
    game::Global<bool (*)(int, std::byte*)> fstat;
    game::Global<std::ptrdiff_t (*)(int, std::byte*, std::size_t)> read;
    game::Global<void (*)(int)> close;
};

inline constexpr std::size_t status_buffer_size = 40;
inline constexpr std::uint32_t worker_stack_size = 0x40000;
inline constexpr std::uint32_t loader_priority = 2;

[[nodiscard]] std::string on_disk(std::string_view path);
[[nodiscard]] std::vector<std::byte> read_file(const FileCalls& calls, const std::string& path);

}
