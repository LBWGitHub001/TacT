#ifndef TACT_EXAMPLES_11_TIMESTAMP_APPLICATION_HPP
#define TACT_EXAMPLES_11_TIMESTAMP_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_11_timestamp
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 写入带时间戳的姿态。
struct Imu : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "FrameTime">>
{
  using Module::Module;
  Pose * yaw = nullptr;
  void init() override { InitBus(yaw); }
  int time = 10;
  void run() override
  {
    yaw->put(tact::Timestamp{time}, time + 2);
    yaw->put(tact::Timestamp{time + 10}, time + 14);
    send<"FrameTime">(int{time});
    time += 20;
  }
};

/// 只读访问姿态，缺失时保持无效标志。
struct Aim : tact::Module<Host, tact::Listen<"FrameTime">,
                          tact::InPort<int, "FrameTime">>
{
  using Module::Module;
  Pose::ReadOnly yaw;
  int result = -1;
  void init() override { InitBus(yaw); }
  int limit = 10;
  void run() override
  {
    const auto * event = get<"FrameTime">();
    if (!event) return;
    auto sample = yaw.at(tact::Timestamp{*event});
    result = sample ? *sample->get() : -1;
    std::cout << "historical=" << result << " time=" << *event << std::endl;
    if (*event >= 10 + 20 * (limit - 1)) this->parent().request_stop();
  }
};

/// 使用采集时间查询对应姿态。
struct Application : Host
{
  Imu imu{*this};
  Aim aim{*this};
};

} // namespace lesson_11_timestamp

#endif // TACT_EXAMPLES_11_TIMESTAMP_APPLICATION_HPP
