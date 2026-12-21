#ifndef TACT_PROJECTS_03_RADAR_STATION_TYPES_HPP
#define TACT_PROJECTS_03_RADAR_STATION_TYPES_HPP

#include "tact/tact.hpp"

namespace project_03_radar_station
{
using Host = tact::Application<>;

struct Sample
{
  int id = 0;
  int stamp = 0;
  int x = 0;
};

struct Pair
{
  int id = 0;
  int stamp = 0;
  int x = 0;
};

}  // namespace project_03_radar_station

#endif
