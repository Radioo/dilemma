#include "features/known_files.h"

#include "core/remembered.h"
#include "core/song_files.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <intrin.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <set>
#include <system_error>

namespace dilemma::known_files {

namespace {

constexpr std::uintptr_t import_call_size = 6;
constexpr std::size_t read_at_once = 0x10000;
constexpr std::size_t status_size = avs::status_buffer_size;

using Lstat = bool(__cdecl*)(const char* path, std::byte* status);

struct Missing {};

Layout g_layout;
std::set<std::string, std::less<>> g_files;
Remembered<std::string, Missing> g_missing;
Lstat g_lstat = nullptr;
std::uintptr_t g_looked_up = 0;

std::string on_disk(std::string_view path)
{
    return std::format(".{}", path);
}

void remember_files_in(std::string_view folder)
{
    std::error_code failed;
    for (std::filesystem::directory_iterator file(on_disk(folder), failed), end; !failed && file != end;
        file.increment(failed)) {
        g_files.insert(std::format("{}/{}", folder, file->path().filename().string()));
    }
}

void look_up_missing(const std::string& path)
{
    std::array<std::byte, status_size> status{};
    if (!g_files.contains(path) && !g_lstat(path.c_str(), status.data())) {
        g_missing.remember(path, {});
    }
}

void look_up_missing_files()
{
    for (const std::string& preview : starting_with(song_files::preview_folder)) {
        std::ranges::for_each(song_files::looked_up_for_preview(preview), look_up_missing);
    }
    game_log::write("music select: missing song files looked up");
}

int thread_main(void*)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    try {
        look_up_missing_files();
    } catch (const std::exception& error) {
        game_log::write(std::format("music select: looking up the song files stopped, {}", error.what()));
    }
    return 0;
}

bool __cdecl on_lstat(const char* path, std::byte* status)
{
    static const int worker
        = g_layout.thread_create.get()(thread_main, nullptr, avs::worker_stack_size, avs::loader_priority);
    const bool only_existence = worker > 0 && address_of(_ReturnAddress()) == g_looked_up;
    if (only_existence && g_files.contains(std::string_view(path))) {
        return true;
    }
    return !(only_existence && g_missing.find(std::string_view(path))) && g_lstat(path, status);
}

}

std::vector<std::string> starting_with(std::string_view prefix)
{
    const auto first = g_files.lower_bound(prefix);
    const auto last
        = std::find_if(first, g_files.end(), [&](const std::string& file) { return !file.starts_with(prefix); });
    return {first, last};
}

void bring_into_file_cache(const std::string& path)
{
    std::ifstream file(on_disk(path), std::ios::binary);
    std::vector<char> part(read_at_once);
    while (file.read(part.data(), static_cast<std::streamsize>(part.size()))) {
    }
}

bool install(const Layout& layout)
{
    if (!game::matches(layout.existence_looked_up)) {
        return false;
    }
    g_layout = layout;
    remember_files_in(song_files::preview_folder);
    remember_files_in(song_files::jacket_folder);
    game_log::write(std::format("music select: {} song files listed", g_files.size()));
    const std::uintptr_t import = game::address(layout.lstat_import);
    g_lstat = read<Lstat>(import);
    g_looked_up = game::address(layout.existence_looked_up.rva) + import_call_size;
    game::replace_import(import, on_lstat);
    return true;
}

}
