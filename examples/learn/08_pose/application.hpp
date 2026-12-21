#ifndef TACT_EXAMPLES_LEARN_08_POSE_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_08_POSE_APPLICATION_HPP

#include <iostream>
#include <stdexcept>
#include <string>

#include "tact/tact.hpp"

namespace learn_08_pose
{
using Host = tact::Application<>;

struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { init_memory<int, "GimbalYaw">(8); }
};

struct Aim : tact::Module<Host, tact::Timer<200>>
{
  using Module::Module;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  tact::GlobalWrite<int, "GimbalYaw"> writer;
  int ticks = 0;
  int limit = 10;
  int missing = 0;
  int recovered = 0;
  bool bind = true;
  bool skip_initial = false;
  std::string error;
  void init() override
  {
    if (bind)
    {
      InitBus(yaw);
      InitBus(writer);
      if (yaw.latest() == nullptr) ++missing;
    }
  }
  void run() override
  {
    ++ticks;
    if (!bind)
    {
      try
      {
        (void)yaw.value();
      }
      catch (const std::exception & e)
      {
        error = e.what();
        std::cout << "unbound=" << error << std::endl;
        this->parent().request_stop();
        return;
      }
    }
    if (ticks == 1 && yaw.latest() == nullptr) ++missing;
    if (ticks == 2) writer.put(tact::Timestamp{2}, 15);
    if (const int * value = yaw.latest())
    {
      recovered = *value;
      std::cout << "missing=" << missing << " recovered=" << recovered << std::endl;
    }
    if (ticks >= limit) this->parent().request_stop();
  }
};

using BoundApp = tact::Application<Home, Aim>;
using EmptyApp = tact::Application<Aim>;
using UnboundApp = tact::Application<Aim>;
using Application = BoundApp;

}  // namespace learn_08_pose

#endif
