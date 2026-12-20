#ifndef TACT_EXAMPLES_25_TRACKING_APPLICATION_HPP
#define TACT_EXAMPLES_25_TRACKING_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_25_tracking
{
using Host = tact::Application<>;

/// 在模拟 SDK 的回调线程中提交帧号。调用方必须在销毁设备前回收线程。
struct Camera : tact::Device<Host, tact::OutPort<int, tact::Topic<"RawFrame">>>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { this->Port::send<tact::Topic<"RawFrame">>(int{frame}); }
};

/// 把模拟亮度转换为有效观测。
struct Detector : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RawFrame">>,
                               tact::OutPort<bool, tact::Topic<"TargetVisible">>>
{
  using Module::Module;

  void run() override
  {
    if (const auto * frame = this->Port::get<tact::Topic<"RawFrame">>()) {
      this->Port::send<tact::Topic<"TargetVisible">>(*frame > 50);
    }
  }
};
using State = tact::LocalBus<int, tact::Topic<"TrackCount">>;
struct Tracker;
/// 过程与所属模块访问同一局部槽。
struct Count : tact::Process<Tracker>
{
  using Process::Process;
  State * state = nullptr;
  void init() override { CREATE_LOCAL_BUS(state); }
  void run() override { state->put(state->get_or(0) + 1); }
};

/// 连续两帧可见才确认目标，丢失时清零。
struct Tracker
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<bool, tact::Topic<"TargetVisible">>>
{
  using Module::Module;
  State * state = nullptr;
  Count count{*this};
  bool locked = false;
  void init() override { CREATE_LOCAL_BUS(state); }
  void run() override
  {
    if (const bool * seen = this->Port::get<tact::Topic<"TargetVisible">>()) {
      if (*seen) {
        count.run();
      } else {
        state->put(0);
      }
      locked = state->value() >= 2;
    }
  }
};

/// 用局部状态记录连续命中，模拟丢失后的复位。
struct Application : Host
{
  Camera camera{*this};
  Detector detector{*this};
  Tracker tracker{*this};
};

static_assert(tact::check_application<Camera, Detector, Tracker>());
}  // namespace lesson_25_tracking

#endif  // TACT_EXAMPLES_25_TRACKING_APPLICATION_HPP
