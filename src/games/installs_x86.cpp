#include "games/installs.h"

#include "games/booth/install.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/install.h"
#include "games/infinite_infection/install.h"

namespace dilemma {

void install_build(Build build, const Config& config)
{
    switch (build) {
    case Build::booth:
        booth::install(config);
        break;
    case Build::infinite_infection:
        infinite_infection::install(config);
        break;
    case Build::gravity_wars:
        gravity_wars::install(gravity_wars::Edition::gravity_wars, config);
        break;
    case Build::heavenly_haven:
        gravity_wars::install(gravity_wars::Edition::heavenly_haven, config);
        break;
    case Build::vivid_wave:
        break;
    }
}

}
