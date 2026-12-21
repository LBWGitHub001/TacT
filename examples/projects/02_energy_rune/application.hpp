#ifndef TACT_PROJECTS_02_ENERGY_RUNE_APPLICATION_HPP
#define TACT_PROJECTS_02_ENERGY_RUNE_APPLICATION_HPP

#include "modules/station.hpp"

namespace project_02_energy_rune
{
using Application =
    tact::Application<SmallSource, LargeSource, Select, Predictor, Striker, Activator, Driver,
                      Watchdog>;
}  // namespace project_02_energy_rune

#endif
