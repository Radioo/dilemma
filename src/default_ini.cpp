#include "core/config.h"

#include <filesystem>

int main()
{
    try {
        const std::filesystem::path ini = std::filesystem::current_path() / "dilemma.ini";
        std::filesystem::remove(ini);
        static_cast<void>(dilemma::load_config(ini));
        return std::filesystem::exists(ini) ? 0 : 1;
    } catch (...) {
        return 1;
    }
}
