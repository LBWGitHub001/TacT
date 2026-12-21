#ifndef TACT_EXAMPLES_LEARN_LAB_H_TRACKING_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_H_TRACKING_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace learn_lab_h_tracking
{
using Host = tact::Application<>;

struct Camera : tact::Device<Host, tact::OutPort<int, "RawFrame">>
{
  using Device::Device;
  void on_frame(int frame) { send<"RawFrame">(int{frame}); }
};

struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<int, "RawFrame">,
                               tact::OutPort<bool, "TargetVisible">>
{
  using Module::Module;
  void run() override
  {
    if (const auto * frame = get<"RawFrame">()) send<"TargetVisible">(*frame > 50);
  }
};

struct Tracker;
struct Count : tact::Process<Tracker>
{
  using Process::Process;
  tact::LocalRW<int, "TrackCount"> state;
  void init() override { InitBus(state); }
  void run() override { state.put(state.get_or(0) + 1); }
};

struct Tracker : tact::Module<Host, tact::Listen<"TargetVisible">, tact::InPort<bool, "TargetVisible">>
{
  using Module::Module;
  tact::LocalRW<int, "TrackCount"> state;
  Count count{*this};
  bool locked = false;
  int mode = 0;
  int received = 0;
  int limit = 12;
  bool valid = true;
  void init() override { InitBus(state); }
  void run() override
  {
    const bool * seen = get<"TargetVisible">();
    if (!seen) return;
    if (mode == 1)
    {
      state.put(0);
      locked = false;
      std::cout << "mode_switch locked=" << locked << std::endl;
      mode = 2;
    }
    else if (*seen) count.run();
    else state.put(0);
    locked = state.value() >= 2;
    ++received;
    if (received % 3 == 0)
      std::cout << "locked=" << locked << " count=" << state.value() << std::endl;
    if (received >= limit) this->parent().request_stop();
  }
};

struct Replay : tact::Module<Host, tact::Timer<120>, tact::Depends<Camera>>
{
  using Module::Module;
  int tick = 0;
  void run() override
  {
    const int score = tick < 6 ? 70 : (tick < 9 ? 0 : 70);
    getComponent<Camera>().on_frame(score);
    ++tick;
  }
};

using Application = tact::Application<Camera, Detector, Tracker, Replay>;
}  // namespace learn_lab_h_tracking
#endif
