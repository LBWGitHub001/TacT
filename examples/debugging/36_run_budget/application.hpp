#pragma once

#include <chrono>
#include <thread>
#include "tact/tact.hpp"

namespace lesson_36_run_budget
{
using Host = tact::Application<>;

struct Camera : tact::Module<Host, tact::Timer<500>, tact::OutPort<int, "Frame">>
{
  using Module::Module;
  int sequence = 0;
  void run() override { send<"Frame">(int{++sequence}); }
};

struct Detector : tact::Module<Host, tact::Listen<"Frame">, tact::InPort<int, "Frame">>
{
  using Module::Module;
  bool slow = false;
  int limit = 20;
  int processed = 0;

  void run() override
  {
    if (!get<"Frame">()) return;
    // 模拟一次阻塞的图像处理调用。触发节奏由 Camera 决定。
    if (slow) std::this_thread::sleep_for(std::chrono::milliseconds(80));
    if (++processed == limit) parent().request_stop();
  }
};

struct Application : tact::System<Camera, Detector>
{
  Camera camera{*this};
  Detector detector{*this};
};
}  // namespace lesson_36_run_budget
