#include "features/pin_box.h"

#include "core/sighting.h"

#include <utility>

namespace dilemma::pin_box {

namespace {

constexpr Field<std::uint32_t> digit_count{0x0C};
constexpr std::uint32_t pin_length = 4;

Sighting g_seen;
bool g_erase_wanted = false;

}

std::optional<std::uint32_t> digits_after_erasing(std::uintptr_t open_box)
{
    g_seen.see();
    const std::uint32_t count = digit_count.get(open_box);
    if (!std::exchange(g_erase_wanted, false) || count == 0 || count >= pin_length) {
        return std::nullopt;
    }
    digit_count.set(open_box, count - 1);
    return count - 1;
}

void count_update()
{
    g_seen.count_update();
}

bool is_open()
{
    return g_seen.recent();
}

void erase_digit()
{
    g_erase_wanted = true;
}

}
