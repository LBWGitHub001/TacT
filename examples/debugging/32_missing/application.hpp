#ifndef TACT_EXAMPLES_32_MISSING_APPLICATION_HPP
#define TACT_EXAMPLES_32_MISSING_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_32_missing
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 写入带时间戳的姿态。
struct Imu : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Pose * yaw = nullptr;
  void init() override { CREATE_GLOBAL_BUS(yaw); }
  void run() override { yaw->put(tact::Timestamp{1}, 15); }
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

/// 先读空槽，随后写入并恢复。
struct Application : Host
{
  Aim aim{*this};
  Imu imu{*this};
};

}  // namespace lesson_32_missing

#endif  // TACT_EXAMPLES_32_MISSING_APPLICATION_HPP
