#ifndef TACT_EXAMPLES_09_GLOBAL_BUS_APPLICATION_HPP
#define TACT_EXAMPLES_09_GLOBAL_BUS_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_09_global_bus
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 写入带时间戳的姿态。
struct Imu : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "PoseReady">>
{
  using Module::Module;
  Pose * yaw = nullptr;
  void init() override { InitBus(yaw); }
  int tick = 0;
  void run() override
  {
    ++tick;
    yaw->put(tact::Timestamp{tick}, 14 + tick);
    send<"PoseReady">(int{tick});
  }
};

/// 只读访问姿态，缺失时保持无效标志。
struct Aim : tact::Module<Host, tact::Listen<"PoseReady">,
                          tact::InPort<int, "PoseReady">>
{
  using Module::Module;
  Pose::ReadOnly yaw;
  int result = -1;
  void init() override { InitBus(yaw); }
  int limit = 10;
  void run() override
  {
    const auto * event = get<"PoseReady">();
    if (!event) return;
    if (const int * value = yaw.latest()) result = *value;
    std::cout << "yaw=" << result << std::endl;
    if (*event >= limit) this->parent().request_stop();
  }
};

/// 一个模块写入姿态，另一个模块只读访问。
struct Application : Host
{
  Imu imu{*this};
  Aim aim{*this};
};

} // namespace lesson_09_global_bus

#endif // TACT_EXAMPLES_09_GLOBAL_BUS_APPLICATION_HPP
