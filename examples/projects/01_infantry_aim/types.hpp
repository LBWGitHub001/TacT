#ifndef TACT_PROJECTS_01_INFANTRY_AIM_TYPES_HPP
#define TACT_PROJECTS_01_INFANTRY_AIM_TYPES_HPP

#include "tact/tact.hpp"

namespace project_01_infantry_aim
{
using Host = tact::Application<>;

struct Frame
{
  int id = 0;
  int pixel = 0;
  bool visible = false;
};

struct Command
{
  int id = 0;
  int correction = 0;
  bool valid = false;
};

struct Event
{
  Frame frame;
  int yaw = 0;
  bool has_yaw = false;
};

}  // namespace project_01_infantry_aim

#endif
