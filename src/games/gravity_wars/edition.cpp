#include "games/gravity_wars/edition.h"

namespace dilemma::gravity_wars {

namespace {

Edition g_running = Edition::gravity_wars;

}

void run_on(Edition edition)
{
    g_running = edition;
}

Edition running_edition()
{
    return g_running;
}

}
