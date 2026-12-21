#ifndef TACT_PROJECTS_05_REFEREE_STATION_TYPES_HPP
#define TACT_PROJECTS_05_REFEREE_STATION_TYPES_HPP

#include "tact/tact.hpp"

namespace project_05_referee_station
{
using Host = tact::Application<>;

struct Event
{
  int phase = 0;
  int hp = 0;
};

}  // namespace project_05_referee_station

#endif
