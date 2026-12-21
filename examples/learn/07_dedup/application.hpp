#ifndef TACT_EXAMPLES_LEARN_07_DEDUP_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_07_DEDUP_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace learn_07_dedup
{
using Host = tact::Application<>;

struct Frame
{
  int id;
};

struct Camera : tact::Device<Host, tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  void replay(int id) { send<"RawFrame">(Frame{id}); }
};

struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">,
                               tact::OutPort<int, "AimCommand">>
{
  using Module::Module;
  int last_member = -1;
  tact::LocalRW<int, "ProcessedFrame"> last_bus;
  int produced = 0;
  int duplicates = 0;
  int seen = 0;
  bool use_bus = false;
  void init() override { InitBus(last_bus); }
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    ++seen;
    const int previous = use_bus ? last_bus.get_or(-1) : last_member;
    if (frame->id <= previous)
    {
      ++duplicates;
      std::cout << "dedup id=" << frame->id << " produced=" << produced << std::endl;
      if (duplicates >= 1 && produced >= 3) this->parent().request_stop();
      return;
    }
    if (use_bus) last_bus.put(frame->id);
    else last_member = frame->id;
    ++produced;
    send<"AimCommand">(frame->id);
    std::cout << "result id=" << frame->id << " produced=" << produced << std::endl;
  }
};

struct Sink : tact::Module<Host, tact::Listen<"AimCommand">, tact::InPort<int, "AimCommand">>
{
  using Module::Module;
  int received = 0;
  void run() override
  {
    if (get<"AimCommand">()) ++received;
  }
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>>
{
  using Module::Module;
  int tick = 0;
  int limit = 4;
  void run() override
  {
    const int ids[] = {42, 43, 44, 44};
    if (tick < 8) getComponent<Camera>().replay(ids[tick % 4]);
    ++tick;
  }
};

using Application = tact::Application<Camera, Detector, Sink, Replay>;

}  // namespace learn_07_dedup

#endif
