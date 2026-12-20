#ifndef TACT_EXAMPLES_18_DEVICE_APPLICATION_HPP
#define TACT_EXAMPLES_18_DEVICE_APPLICATION_HPP

#include <thread>

#include "tact/tact.hpp"

namespace lesson_18_device
{
using Host = tact::Application<>;

/// 在模拟 SDK 的回调线程中提交帧号。调用方必须在销毁设备前回收线程。
struct Camera : tact::Device<Host, tact::OutPort<int, tact::Topic<"RawFrame">>>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { this->Port::send<tact::Topic<"RawFrame">>(int{frame}); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::InputTrigger<tact::Topic<"RawFrame">>,
                               tact::InPort<int, tact::Topic<"RawFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"RawFrame">>()) {
      result = *input;
      this->parent().request_stop();
    }
  }
};

/// 由外部线程向等待输入的模块交付一帧。
struct Application : Host
{
  Camera camera{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Camera, Receiver>());
}  // namespace lesson_18_device

#endif  // TACT_EXAMPLES_18_DEVICE_APPLICATION_HPP
