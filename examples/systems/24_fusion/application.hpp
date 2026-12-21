#ifndef TACT_EXAMPLES_24_FUSION_APPLICATION_HPP
#define TACT_EXAMPLES_24_FUSION_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_24_fusion
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 由调用方提交模拟相机帧号，Device 本身不开线程。
struct Camera : tact::Device<Host, tact::OutPort<int, "RawFrame">>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { send<"RawFrame">(int{frame}); }
};

/// 帧号模拟采集时间，未命中时明确丢弃旧结果。
struct Fusion : tact::Module<Host, tact::Listen<"RawFrame">,
                             tact::InPort<int, "RawFrame">>
{
  using Module::Module;
  Pose::ReadOnly yaw;
  int matched = -1;
  int misses = 0;
  int received = 0;
  int limit = 10;
  bool valid = true;
  void init() override { InitBus(yaw); }
  void run() override
  {
    const int * frame = get<"RawFrame">();
    if (!frame) return;
    auto pose = yaw.at(tact::Timestamp{*frame});
    if (pose)
    {
      matched = *pose->get();
    }
    else
    {
      ++misses;
      std::cout << "yaw=" << matched << " misses=" << misses << std::endl;
      valid &= matched == *frame + 1;
      matched = -1;
    }
    if (++received >= 2 * limit) this->parent().request_stop();
  }
};

struct Imu : tact::Module<Host, tact::Timer<500>>
{
  Imu(Host & host, Camera & camera) : Module(host), camera(camera) {}

  Camera & camera;
  Pose * yaw = nullptr;
  int time = 10;
  bool aligned = true;
  void init() override { InitBus(yaw); }
  void run() override
  {
    if (aligned)
    {
      yaw->put(tact::Timestamp{time}, time + 2);
      yaw->put(tact::Timestamp{time + 10}, time + 14);
      camera.on_frame(time);
    }
    else
    {
      camera.on_frame(time + 1);
      time += 20;
    }
    aligned = !aligned;
  }
};

/// 回放一帧命中和一帧缺失的姿态数据。
struct Application : Host
{
  Camera camera{*this};
  Fusion fusion{*this};
  Imu driver{*this, camera};
};

static_assert(tact::check_application<Camera, Fusion>());
} // namespace lesson_24_fusion

#endif // TACT_EXAMPLES_24_FUSION_APPLICATION_HPP
