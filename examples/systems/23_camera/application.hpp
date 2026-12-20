#ifndef TACT_EXAMPLES_23_CAMERA_APPLICATION_HPP
#define TACT_EXAMPLES_23_CAMERA_APPLICATION_HPP

#include <cstdint>

#include "tact/tact.hpp"

namespace lesson_23_camera
{
using Host = tact::Application<>;

/// 在模拟 SDK 的回调线程中提交帧号。调用方必须在销毁设备前回收线程。
struct Camera : tact::Device<Host, tact::OutPort<int, tact::Topic<"RawFrame">>>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { this->Port::send<tact::Topic<"RawFrame">>(int{frame}); }
};

/// 最低位控制预览，次低位控制录像。
struct Policy : tact::Module<Host, tact::SelfTrigger,
                             tact::OutPort<tact::FanoutControl, tact::Topic<"FrameRouteMask">>>
{
  using Module::Module;
  std::uint64_t mask = 1;
  void run() override
  {
    this->Port::send<tact::Topic<"FrameRouteMask">>(tact::FanoutControl{mask});
  }
};
using Split = tact::DataFanout<Host, int, tact::Topic<"RawFrame">, tact::Topic<"FrameRouteMask">,
                               tact::Topic<"PreviewFrame">, tact::Topic<"RecordFrame">>;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Preview
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"PreviewFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"PreviewFrame">>()) {
      result = *input;
    }
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Recorder
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RecordFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"RecordFrame">>()) {
      result = *input;
    }
  }
};

/// 用设备回调驱动可独立关闭的录像分支。
struct Application : Host
{
  Camera camera{*this};
  Policy policy{*this};
  Split split{*this};
  Preview preview{*this};
  Recorder recorder{*this};
};

static_assert(tact::check_application<Camera, Policy, Split, Preview, Recorder>());
}  // namespace lesson_23_camera

#endif  // TACT_EXAMPLES_23_CAMERA_APPLICATION_HPP
