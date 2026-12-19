#include "dllmain.h"

#include "core/config.h"
#include "games/booth/install.h"
#include "games/gravity_wars/install.h"
#include "games/infinite_infection/install.h"
#include "hook/build.h"
#include "hook/game_module.h"

#include <windows.h>

#include <array>
#include <filesystem>
#include <optional>

namespace {

using namespace dilemma;

constexpr const char* game_module_name = "soundvoltex.dll";

std::filesystem::path module_path(HMODULE self)
{
    std::array<wchar_t, MAX_PATH> path{};
    GetModuleFileNameW(self, path.data(), static_cast<DWORD>(path.size()));
    return path.data();
}

void install(HMODULE self, HMODULE game_module)
{
    const std::filesystem::path ini = module_path(self).replace_extension(".ini");
    const std::uintptr_t soundvoltex = game::module_base(game_module);
    const std::optional<Build> build = identify_build(soundvoltex);
    if (!build) {
        return;
    }
    game::attach(soundvoltex);
    const Config config = load_config(ini);
    switch (*build) {
    case Build::booth:
        booth::install(config);
        break;
    case Build::infinite_infection:
        infinite_infection::install(config);
        break;
    case Build::gravity_wars:
        gravity_wars::install(config);
        break;
    }
}

DWORD WINAPI install_once_loaded(LPVOID self)
{
    install(static_cast<HMODULE>(self), game::wait_for_module(game_module_name));
    return 0;
}

}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason != DLL_PROCESS_ATTACH) {
        return TRUE;
    }
    DisableThreadLibraryCalls(instance);
    if (HMODULE game_module = GetModuleHandleA(game_module_name)) {
        install(instance, game_module);
    } else if (HANDLE thread = CreateThread(nullptr, 0, install_once_loaded, instance, 0, nullptr)) {
        CloseHandle(thread);
    }
    return TRUE;
}
