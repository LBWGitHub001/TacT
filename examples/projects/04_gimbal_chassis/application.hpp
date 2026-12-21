#ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_APPLICATION_HPP
#define TACT_PROJECTS_04_GIMBAL_CHASSIS_APPLICATION_HPP

#include "modules/station.hpp"

namespace project_04_gimbal_chassis
{
using Application =
    tact::Application<Home, Imu, GimbalServer, ChassisServer, Operator, GimbalFollow, ChassisDrive,
                      Replay, Watchdog>;
}  // namespace project_04_gimbal_chassis

#endif
