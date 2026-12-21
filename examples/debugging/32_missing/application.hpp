#ifndef TACT_EXAMPLES_32_MISSING_APPLICATION_HPP
#define TACT_EXAMPLES_32_MISSING_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_32_missing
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
  bool missing = false;
  void init() override
  {
    InitBus(yaw);
    missing = yaw.latest() == nullptr;
  }
  int limit = 10;
  void run() override
  {
    const auto * event = get<"PoseReady">();
    if (!event) return;
    if (const int * value = yaw.latest()) result = *value;
    std::cout << "missing=" << missing << " recovered=" << result << std::endl;
    if (*event >= limit) this->parent().request_stop();
  }
};

/// 先读空槽，随后写入并恢复。
struct Application : Host
{
  Aim aim{*this};
  Imu imu{*this};
};

} // namespace lesson_32_missing

#endif // TACT_EXAMPLES_32_MISSING_APPLICATION_HPP
