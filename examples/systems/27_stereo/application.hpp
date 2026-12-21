#ifndef TACT_EXAMPLES_27_STEREO_APPLICATION_HPP
#define TACT_EXAMPLES_27_STEREO_APPLICATION_HPP

#include <thread>
#include <iostream>

#include "tact/tact.hpp"

namespace lesson_27_stereo
{
using Host = tact::Application<>;

/// 由调用方提交模拟相机帧号，Device 本身不开线程。
struct LeftCamera : tact::Device<Host, tact::OutPort<int, "LeftFrame">>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { send<"LeftFrame">(int{frame}); }
};

/// 由调用方提交模拟相机帧号，Device 本身不开线程。
struct RightCamera : tact::Device<Host, tact::OutPort<int, "RightFrame">>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { send<"RightFrame">(int{frame}); }
};

/// 两个回调都完成后，检查帧号是否相同。
struct Stereo : tact::Module<Host, tact::Signal, tact::InPort<int, "LeftFrame">,
                             tact::InPort<int, "RightFrame">>
{
  using Module::Module;
  int paired = -1;
  int limit = 10;
  int pairs = 0;
  bool valid = true;
  void run() override
  {
    const auto * left = get<"LeftFrame">();
    const auto * right = get<"RightFrame">();
    paired = left && right && *left == *right ? *left : -1;
    std::cout << "paired=" << paired << std::endl;
    valid &= paired == 42 + pairs;
    if (++pairs >= limit) this->parent().request_stop();
  }
};

struct StereoSource : tact::Module<Host, tact::Timer<1000>>
{
  StereoSource(Host & host, LeftCamera & left, RightCamera & right, Stereo & stereo)
      : Module(host), left(left), right(right), stereo(stereo)
  {
  }

  LeftCamera & left;
  RightCamera & right;
  Stereo & stereo;
  int frame = 42;
  void run() override
  {
    std::jthread a([this] { left.on_frame(frame); });
    std::jthread b([this] { right.on_frame(frame); });
    a.join();
    b.join();
    stereo.notify();
    ++frame;
  }
};

/// 让两个设备并发发布帧号，配对后再处理。
struct Application : Host
{
  LeftCamera left{*this};
  RightCamera right{*this};
  Stereo stereo{*this};
  StereoSource driver{*this, left, right, stereo};
};

static_assert(tact::check_application<LeftCamera, RightCamera, Stereo>());
} // namespace lesson_27_stereo

#endif // TACT_EXAMPLES_27_STEREO_APPLICATION_HPP
