#pragma once

#include "hook/avs_files.h"
#include "hook/game_module.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dilemma::song_previews {

struct SlotLayout {
    std::uintptr_t (*samples_to_fill)(std::uintptr_t slot, std::size_t size);
    Field<std::uint32_t> samples_size;
    std::uintptr_t format;
};

struct Layout {
    avs::ThreadCreate thread_create;
    avs::FileCalls files;
    CodeSite load_file;
    std::uintptr_t file_buffer;
    std::uintptr_t stop_slot;
    std::uintptr_t fill_slot;
    std::uintptr_t preview_slot;
    CodeSite decode_call;
    std::uintptr_t decode;
    SlotLayout slot;
};

[[nodiscard]] bool install(const Layout& layout);
void ask(std::string_view path);
[[nodiscard]] bool loading();

}
