#include "games/installs.h"

#include "games/vivid_wave/install.h"

namespace dilemma {

void install_build(Build build, const Config& config)
{
    if (build == Build::vivid_wave) {
        vivid_wave::install(config);
    }
}

}
