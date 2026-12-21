#ifndef TACT_PROJECTS_01_INFANTRY_AIM_APPLICATION_HPP
#define TACT_PROJECTS_01_INFANTRY_AIM_APPLICATION_HPP

#include "modules/station.hpp"

namespace project_01_infantry_aim
{
struct Application : tact::Application<tact::Parameter<Host>, Probe, Home, Camera, Split, Preview,
                                       Recorder, Detector, Uart, Replay, Watchdog>
{
  Application()
      : Application(std::string{"exposure: 3\n"})
  {
  }
  explicit Application(std::string yaml)
      : tact::Application<tact::Parameter<Host>, Probe, Home, Camera, Split, Preview, Recorder,
                          Detector, Uart, Replay, Watchdog>(
            tact::componentArgs<tact::Parameter<Host>>(std::move(yaml)))
  {
  }
};
}  // namespace project_01_infantry_aim

#endif
