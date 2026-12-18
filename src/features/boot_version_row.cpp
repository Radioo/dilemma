#include "features/boot_version_row.h"

#include "dilemma_version.h"
#include "features/game_text.h"
#include "hook/game_module.h"

namespace dilemma::boot_version_row {

namespace {

using game_text::Color;
using game_text::PrintColored;

constexpr int name_x = 50;
constexpr int separator_x = 350;
constexpr int status_x = 360;
constexpr int first_row_y = 100;
constexpr int row_height = 20;
constexpr int game_rows = 5;
constexpr int version_row_y = first_row_y + game_rows * row_height;

PrintColored g_print_colored = nullptr;
safetyhook::MidHook g_rows_start;

void print(int x, const Color& color, const char* text)
{
    g_print_colored(x, version_row_y, &color, "%s", text);
}

void on_rows_start(safetyhook::Context&)
{
    print(name_x, game_text::white, "DILEMMA");
    print(separator_x, game_text::white, ":");
    print(status_x, game_text::cyan, version.data());
}

}

bool install(const Layout& layout)
{
    if (!game::matches(layout.rows_start) || !game::matches(layout.print_colored)) {
        return false;
    }
    g_print_colored = function_at<PrintColored>(game::address(layout.print_colored.rva));
    g_rows_start = game::mid_hook_at(layout.rows_start, on_rows_start);
    return static_cast<bool>(g_rows_start);
}

}
