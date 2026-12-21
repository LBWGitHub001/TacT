#ifndef TACT_EXAMPLES_25_TRACKING_APPLICATION_HPP
#define TACT_EXAMPLES_25_TRACKING_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_25_tracking
{
using Host = tact::Application<>;

/// 由调用方提交模拟相机帧号，Device 本身不开线程。
struct Camera : tact::Device<Host, tact::OutPort<int, "RawFrame">>
{
  using Device::Device;
  /// @param frame SDK 提供的帧号
  void on_frame(int frame) { send<"RawFrame">(int{frame}); }
};

/// 把模拟亮度转换为有效观测。
struct Detector : tact::Module<Host, tact::Listen<"RawFrame">,
                               tact::InPort<int, "RawFrame">,
                               tact::OutPort<bool, "TargetVisible">>
{
  using Module::Module;

  void run() override
  {
    if (const auto * frame = get<"RawFrame">())
    {
      send<"TargetVisible">(*frame > 50);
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
  void init() override { InitBus(state); }
  void run() override { state->put(state->get_or(0) + 1); }
};

/// 连续两帧可见才确认目标，丢失时清零。
struct Tracker : tact::Module<Host, tact::Listen<"TargetVisible">,
                              tact::InPort<bool, "TargetVisible">>
{
  using Module::Module;
  State * state = nullptr;
  Count count{*this};
  bool locked = false;
  bool valid = true;
  int received = 0;
  int limit = 10;
  void init() override { InitBus(state); }
  void run() override
  {
    if (const bool * seen = get<"TargetVisible">())
    {
      if (*seen)
      {
        count.run();
      }
      else
      {
        state->put(0);
      }
      const bool previous = locked;
      locked = state->value() >= 2;
      if (++received % 3 == 0)
      {
        std::cout << "locked=" << previous << " after_loss=" << locked << std::endl;
        valid &= previous == (received / 3 <= 5) && !locked;
        if (received >= limit * 3) this->parent().request_stop();
      }
    }
  }
};

struct Replay : tact::Module<Host, tact::Timer<333>>
{
  Replay(Host & host, Camera & camera) : Module(host), camera(camera) {}

  Camera & camera;
  int tick = 0;
  void run() override
  {
    const int score = tick % 3 == 0 ? 60 - 2 * (tick / 3) : (tick % 3 == 1 ? 70 : 0);
    camera.on_frame(score);
    ++tick;
  }
};

/// 用局部状态记录连续命中，模拟丢失后的复位。
struct Application : Host
{
  Camera camera{*this};
  Detector detector{*this};
  Tracker tracker{*this};
  Replay driver{*this, camera};
};

static_assert(tact::check_application<Camera, Detector, Tracker>());
} // namespace lesson_25_tracking

#endif // TACT_EXAMPLES_25_TRACKING_APPLICATION_HPP
