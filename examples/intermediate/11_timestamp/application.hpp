#ifndef TACT_EXAMPLES_11_TIMESTAMP_APPLICATION_HPP
#define TACT_EXAMPLES_11_TIMESTAMP_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_11_timestamp
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 写入带时间戳的姿态。
struct Imu : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  Pose * yaw = nullptr;
  void init() override { CREATE_GLOBAL_BUS(yaw); }
  void run() override
  {
    yaw->put(tact::Timestamp{10}, 12);
    yaw->put(tact::Timestamp{20}, 24);
  }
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
    if (auto sample = yaw.at(tact::Timestamp{10})) {
      result = *sample->get();
    }
  }
};

/// 使用采集时间查询对应姿态。
struct Application : Host
{
  Imu imu{*this};
  Aim aim{*this};
};

}  // namespace lesson_11_timestamp

#endif  // TACT_EXAMPLES_11_TIMESTAMP_APPLICATION_HPP
