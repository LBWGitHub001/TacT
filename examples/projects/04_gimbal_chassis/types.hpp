#ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_TYPES_HPP
#define TACT_PROJECTS_04_GIMBAL_CHASSIS_TYPES_HPP

#include "tact/tact.hpp"

namespace project_04_gimbal_chassis
{
using Host = tact::Application<>;

struct ImuSample
{
  int t = 0;
  int yaw = 0;
};

struct Motion
{
  int yaw = 0;
  int vx = 0;
};

}  // namespace project_04_gimbal_chassis

#endif
