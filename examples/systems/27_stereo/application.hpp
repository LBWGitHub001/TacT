#ifndef TACT_EXAMPLES_27_STEREO_APPLICATION_HPP
#define TACT_EXAMPLES_27_STEREO_APPLICATION_HPP

#include <thread>

#include "tact/tact.hpp"

namespace lesson_27_stereo
{
using Host = tact::Application<>;

/// 在模拟 SDK 的回调线程中提交帧号。调用方必须在销毁设备前回收线程。
struct LeftCamera : tact::Device<Host, tact::OutPort<int, tact::Topic<"LeftFrame">>>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { this->Port::send<tact::Topic<"LeftFrame">>(int{frame}); }
};

/// 在模拟 SDK 的回调线程中提交帧号。调用方必须在销毁设备前回收线程。
struct RightCamera : tact::Device<Host, tact::OutPort<int, tact::Topic<"RightFrame">>>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { this->Port::send<tact::Topic<"RightFrame">>(int{frame}); }
};

/// 两个回调都完成后，检查帧号是否相同。
struct Stereo : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"LeftFrame">>,
                             tact::InPort<int, tact::Topic<"RightFrame">>>
{
  using Module::Module;
  int paired = -1;
  void run() override
  {
    const auto * left = this->Port::get<tact::Topic<"LeftFrame">>();
    const auto * right = this->Port::get<tact::Topic<"RightFrame">>();
    paired = left && right && *left == *right ? *left : -1;
  }
};

/// 让两个设备并发发布帧号，配对后再处理。
struct Application : Host
{
  LeftCamera left{*this};
  RightCamera right{*this};
  Stereo stereo{*this};
};

static_assert(tact::check_application<LeftCamera, RightCamera, Stereo>());
}  // namespace lesson_27_stereo

#endif  // TACT_EXAMPLES_27_STEREO_APPLICATION_HPP
