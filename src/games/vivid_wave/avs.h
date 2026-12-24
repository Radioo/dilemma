#pragma once

#include "hook/avs_files.h"
#include "hook/game_module.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::vivid_wave::avs {

using dilemma::avs::loader_priority;
using dilemma::avs::status_buffer_size;
using dilemma::avs::worker_stack_size;

constexpr dilemma::avs::ThreadCreate thread_create{0x67BC38};
constexpr dilemma::avs::FileCalls files{
    .open{0x67BD30},
    .fstat{0x67BCB8},
    .read{0x67BD20},
    .close{0x67BD18},
};
constexpr game::Global<bool (*)(const char*, std::byte*)> lstat{0x67BBB8};
constexpr game::Global<int (*)(const char*)> open_folder{0x67BBC8};
constexpr game::Global<const char* (*)(int)> next_in_folder{0x67BBD0};
constexpr game::Global<void (*)(int)> close_folder{0x67BBD8};

constexpr std::size_t status_size = 36;

}
