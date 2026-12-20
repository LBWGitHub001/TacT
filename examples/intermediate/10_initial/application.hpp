#ifndef TACT_EXAMPLES_10_INITIAL_APPLICATION_HPP
#define TACT_EXAMPLES_10_INITIAL_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_10_initial
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 在消费者运行之前写入安全初值。
struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { this->init_memory<int, tact::Topic<"GimbalYaw">>(8); }
};

/// 只读访问姿态，缺失时保持无效标志。
struct Aim : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Pose::ReadOnly yaw;
  int result = -1;
  void init() override { CREATE_GLOBAL_BUS(yaw); }
  void run() override
  {
    if (const int * value = yaw.latest()) {
      result = *value;
    }
  }
};

/// 在 init 阶段准备共享姿态。
struct Application : Host
{
  Home home{*this};
  Aim aim{*this};
};

}  // namespace lesson_10_initial

#endif  // TACT_EXAMPLES_10_INITIAL_APPLICATION_HPP
