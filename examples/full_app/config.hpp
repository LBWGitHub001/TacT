#ifndef AUTO_AIM_EXAMPLES_FULL_APP_CONFIG_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_CONFIG_HPP

#include "tact/tact.hpp"
#include "topics.hpp"

namespace full_app
{

struct Application;

/// 一次性准备：给裁判模式一个 Idle 初值，CameraSwitch 在尚未收到串口时走客户端路。
///
/// Initial，不是 Module。无 Port、无 Trigger、无线程。
struct Config : tact::Initial<Application>
{
  using Base = tact::Initial<Application>;
  using typename Base::GlobalAccess;

  explicit Config(Application & app) : Base(app) {}

  void init() override
  {
    this->template init_memory<RefereeState, RefereeLatest>(RefereeState{Mode::Idle, 0});
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_CONFIG_HPP
