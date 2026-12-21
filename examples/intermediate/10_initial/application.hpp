#ifndef TACT_EXAMPLES_10_INITIAL_APPLICATION_HPP
#define TACT_EXAMPLES_10_INITIAL_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_10_initial
{
using Host = tact::Application<>;

/// 在消费者运行之前写入安全初值。
struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { init_memory<int, "GimbalYaw">(8); }
};

/// 只读访问姿态，缺失时保持无效标志。
struct Aim : tact::Module<Host, tact::Timer<1000>>
{
  using Module::Module;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  int target = 8;
  int error = 0;
  int result = -1;
  void init() override { InitBus(yaw); }
  int limit = 10;
  void run() override
  {
    if (const int * value = yaw.latest())
    {
      result = *value;
      error = target - result;
    }
    std::cout << "initial=" << result << " error=" << error << std::endl;
    if (++target == 8 + limit) this->parent().request_stop();
  }
};

/// 在 init 阶段准备共享姿态。
struct Application : tact::System<Home, Aim>
{
  Home home{*this};
  Aim aim{*this};
};

} // namespace lesson_10_initial

#endif // TACT_EXAMPLES_10_INITIAL_APPLICATION_HPP
