#ifndef TACT_EXAMPLES_18_DEVICE_APPLICATION_HPP
#define TACT_EXAMPLES_18_DEVICE_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace lesson_18_device
{
using Host = tact::Application<>;

/// 由调用方提交模拟相机帧号，Device 本身不开线程。
struct Camera : tact::Device<Host, tact::OutPort<int, "RawFrame">>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { send<"RawFrame">(int{frame}); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"RawFrame">,
                               tact::InPort<int, "RawFrame">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  void run() override
  {
    const auto * input = get<"RawFrame">();
    if (!input) return;
    result = *input;
    std::cout << "frame=" << result << std::endl;
    if (result >= 41 + limit) this->parent().request_stop();
  }
};

struct SimulatedSdk : tact::Module<Host, tact::Timer<1000>,
                                   tact::Depends<Camera>>
{
  using Module::Module;
  int frame = 42;
  void run() override { getComponent<Camera>().on_frame(frame++); }
};

/// 由外部线程向等待输入的模块连续交付帧号。
using Application = tact::Application<Camera, Receiver, SimulatedSdk>;

} // namespace lesson_18_device

#endif // TACT_EXAMPLES_18_DEVICE_APPLICATION_HPP
