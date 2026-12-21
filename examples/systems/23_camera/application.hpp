#ifndef TACT_EXAMPLES_23_CAMERA_APPLICATION_HPP
#define TACT_EXAMPLES_23_CAMERA_APPLICATION_HPP

#include <cstdint>
#include <iostream>
#include <string>

#include "tact/tact.hpp"

namespace lesson_23_camera
{
using Host = tact::Application<>;

/// 由调用方提交模拟相机帧号，Device 本身不开线程。
struct Camera : tact::Device<Host, tact::OutPort<int, "RawFrame">>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { send<"RawFrame">(int{frame}); }
};

using Split = tact::DataFanout<Host, int, "RawFrame", "FrameRouteMask", "PreviewFrame",
                               "RecordFrame">;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Preview : tact::Module<Host, tact::Listen<"PreviewFrame">,
                              tact::InPort<int, "PreviewFrame">>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    const auto * input = get<"PreviewFrame">();
    if (!input) return;
    result = *input;
    std::cout << "preview=" + std::to_string(result) + "\n" << std::flush;
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Recorder : tact::Module<Host, tact::Listen<"RecordFrame">,
                               tact::InPort<int, "RecordFrame">>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    const auto * input = get<"RecordFrame">();
    if (!input) return;
    result = *input;
    std::cout << "record=" + std::to_string(result) + "\n" << std::flush;
  }
};

struct FrameSource : tact::Module<Host, tact::Timer<475>,
                                  tact::OutPort<tact::FanoutControl, "FrameRouteMask">>
{
  FrameSource(Host & host, Camera & camera, Split & split)
      : Module(host), camera(camera), split(split)
  {
  }

  Camera & camera;
  Split & split;
  int frame = 0;
  int limit = 10;
  void run() override
  {
    if (frame == 2 * limit)
    {
      this->parent().request_stop();
      return;
    }
    ++frame;
    camera.on_frame(40 + frame);
    const std::uint64_t mask = frame % 2 ? 3 : 1;
    send<"FrameRouteMask">(tact::FanoutControl{mask});
    split.run();
  }
};

/// 用设备回调驱动可独立关闭的录像分支。
struct Application : Host
{
  Camera camera{*this};
  Split split{*this};
  Preview preview{*this};
  Recorder recorder{*this};
  FrameSource driver{*this, camera, split};
};

static_assert(tact::check_application<Camera, FrameSource, Split, Preview, Recorder>());
} // namespace lesson_23_camera

#endif // TACT_EXAMPLES_23_CAMERA_APPLICATION_HPP
