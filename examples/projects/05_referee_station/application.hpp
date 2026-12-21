#ifndef TACT_PROJECTS_05_REFEREE_STATION_APPLICATION_HPP
#define TACT_PROJECTS_05_REFEREE_STATION_APPLICATION_HPP

#include "modules/station.hpp"

namespace project_05_referee_station
{
struct Application : tact::Application<tact::Parameter<Host>, Probe, Referee, Split, Hud, Log, Status,
                                       Tuner, Replay, Watchdog>
{
  Application() : Application(std::string{"hp_warn: 50\n"}) {}
  explicit Application(std::string yaml)
      : tact::Application<tact::Parameter<Host>, Probe, Referee, Split, Hud, Log, Status, Tuner,
                          Replay, Watchdog>(
            tact::componentArgs<tact::Parameter<Host>>(std::move(yaml)))
  {
  }
};
}  // namespace project_05_referee_station

#endif
