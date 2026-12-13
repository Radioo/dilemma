#include "hook/build.h"

#include "core/memory.h"

#include <windows.h>

namespace dilemma {

namespace {

constexpr std::uint32_t booth_timestamp = 0x517913B7;

std::uint32_t time_date_stamp(std::uintptr_t module)
{
    const auto dos = read<IMAGE_DOS_HEADER>(module);
    return read<IMAGE_NT_HEADERS32>(module + static_cast<std::uintptr_t>(dos.e_lfanew)).FileHeader.TimeDateStamp;
}

}

bool is_booth(std::uintptr_t soundvoltex)
{
    return time_date_stamp(soundvoltex) == booth_timestamp;
}

}
