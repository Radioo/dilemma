#include "games/vivid_wave/known_song_files.h"

#include "core/memory.h"
#include "core/remembered.h"
#include "core/song_folder.h"
#include "games/vivid_wave/avs.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_log.h"

#include <safetyhook.hpp>

#include <windows.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <format>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::vivid_wave::known_song_files {

namespace {

constexpr CodeSite music_list_loads{0x4C91EE, {0x48, 0x8D, 0x15, 0x53, 0xB4}};
constexpr CodeSite jacket_looked_up{0x6142D8, {0xFF, 0x15, 0xDA, 0x78, 0x06}};
constexpr CodeSite file_looked_up{0x653202, {0xFF, 0x15, 0xB0, 0x89, 0x02}};
constexpr std::uintptr_t import_call_size = 6;

constexpr const char* library = "/data/music";
constexpr std::string_view inside_library = "/data/music/";

struct FileStatus {
    bool found = false;
    std::array<std::byte, avs::status_size> fields{};
};

Remembered<std::string, FileStatus> g_files;

FileStatus look_up(const char* path)
{
    std::array<std::byte, avs::status_buffer_size> buffer{};
    FileStatus status{.found = avs::lstat.get()(path, buffer.data())};
    std::ranges::copy_n(buffer.begin(), avs::status_size, status.fields.begin());
    g_files.remember(path, status);
    return status;
}

void on_look_up(safetyhook::Context& ctx)
{
    const char* const path = static_cast<const char*>(pointer_at(ctx.rcx));
    if (!std::string_view(path).starts_with(inside_library)) {
        return;
    }
    const std::optional<FileStatus> known = g_files.find(std::string_view(path));
    const FileStatus answer = known ? *known : look_up(path);
    write(ctx.rdx, answer.fields);
    ctx.rax = answer.found ? 1 : 0;
    ctx.rip += import_call_size;
}

std::vector<std::string> song_folders()
{
    std::vector<std::string> folders;
    const int folder = avs::open_folder.get()(library);
    if (folder <= 0) {
        return folders;
    }
    while (const char* const name = avs::next_in_folder.get()(folder)) {
        if (!std::string_view(name).starts_with('.')) {
            folders.emplace_back(name);
        }
    }
    avs::close_folder.get()(folder);
    return folders;
}

void open_outside_avs(const std::string& path)
{
    const std::ifstream file(dilemma::avs::on_disk(path), std::ios::binary);
}

void look_up_library()
{
    const std::vector<std::string> folders = song_folders();
    for (const std::string& folder : folders) {
        for (const std::string& file : song_folder::menu_files(library, folder)) {
            open_outside_avs(file);
            look_up(file.c_str());
        }
    }
    game_log::write(std::format("music select: files of {} songs looked up", folders.size()));
}

int thread_main(void*)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    try {
        look_up_library();
    } catch (const std::exception& error) {
        game_log::write(std::format("music select: looking up the song files stopped, {}", error.what()));
    }
    return 0;
}

void on_music_list_loads(safetyhook::Context&)
{
    static bool started = false;
    if (!started) {
        started = true;
        avs::thread_create.get()(thread_main, nullptr, avs::worker_stack_size, avs::loader_priority);
    }
}

constexpr std::array hooks{
    CodeHook{music_list_loads, on_music_list_loads},
    CodeHook{jacket_looked_up, on_look_up},
    CodeHook{file_looked_up, on_look_up},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

}
