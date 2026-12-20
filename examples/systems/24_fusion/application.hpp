#ifndef TACT_EXAMPLES_24_FUSION_APPLICATION_HPP
#define TACT_EXAMPLES_24_FUSION_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_24_fusion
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

/// 在模拟 SDK 的回调线程中提交帧号。调用方必须在销毁设备前回收线程。
struct Camera : tact::Device<Host, tact::OutPort<int, tact::Topic<"RawFrame">>>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { this->Port::send<tact::Topic<"RawFrame">>(int{frame}); }
};

/// 帧号模拟采集时间，未命中时明确丢弃旧结果。
struct Fusion : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RawFrame">>>
{
  using Module::Module;
  Pose::ReadOnly yaw;
  int matched = -1;
  int misses = 0;
  void init() override { CREATE_GLOBAL_BUS(yaw); }
  void run() override
  {
    const int * frame = this->Port::get<tact::Topic<"RawFrame">>();
    if (!frame) return;
    auto pose = yaw.at(tact::Timestamp{*frame});
    if (pose) {
      matched = *pose->get();
    } else {
      matched = -1;
      ++misses;
    }
  }
};

/// 回放一帧命中和一帧缺失的姿态数据。
struct Application : Host
{
  Imu imu{*this};
  Camera camera{*this};
  Fusion fusion{*this};
};

static_assert(tact::check_application<Camera, Fusion>());
}  // namespace lesson_24_fusion

#endif  // TACT_EXAMPLES_24_FUSION_APPLICATION_HPP
