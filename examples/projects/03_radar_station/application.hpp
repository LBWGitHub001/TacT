#ifndef TACT_PROJECTS_03_RADAR_STATION_APPLICATION_HPP
#define TACT_PROJECTS_03_RADAR_STATION_APPLICATION_HPP

#include "modules/station.hpp"

namespace project_03_radar_station
{
using Application =
    tact::Application<LeftCamera, RightCamera, Fusion, Tracker, Reporter, Replay, Watchdog>;
}  // namespace project_03_radar_station

#endif
