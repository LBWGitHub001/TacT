#ifndef TACT_EXAMPLES_LEARN_12_REPLAY_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_12_REPLAY_APPLICATION_HPP

#include <iostream>
#include <optional>
#include <utility>

#include "tact/tact.hpp"

namespace learn_12_replay
{
using Host = tact::Application<>;

struct Frame
{
  int id;
  int pixel;
  bool visible;
};

struct Command
{
  int id;
  int correction;
  bool valid;
};

struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { init_memory<int, "GimbalYaw">(8); }
};

struct Camera : tact::Device<Host, tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  tact::GlobalWrite<int, "GimbalYaw"> yaw;
  int published = 0;
  void init() override { InitBus(yaw); }
  void replay(Frame frame, std::optional<int> angle)
  {
    if (angle) yaw.put(tact::Timestamp{frame.id}, *angle);
    ++published;
    send<"RawFrame">(std::move(frame));
  }
};

struct Detector;
struct Solver : tact::Process<Detector>
{
  using Process::Process;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  void init() override { InitBus(yaw); }
  std::optional<int> solve(const Frame & frame)
  {
    auto sample = yaw.at(tact::Timestamp{frame.id});
    if (!sample || !frame.visible) return std::nullopt;
    return frame.pixel - 320 + *sample->get();
  }
};

struct Aimer : tact::Process<Detector>
{
  using Process::Process;
  Command make(int id, std::optional<int> offset) const
  {
    return {id, offset.value_or(0), offset.has_value()};
  }
};

struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">,
                               tact::OutPort<Command, "AimCommand">>
{
  using Module::Module;
  Solver solver{*this};
  Aimer aimer{*this};
  tact::LocalRW<int, "ProcessedFrame"> last;
  int produced = 0;
  int duplicates = 0;
  int processed = 0;
  void init() override { InitBus(last); }
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    ++processed;
    if (frame->id <= last.get_or(-1))
    {
      ++duplicates;
      std::cout << "dedup id=" << frame->id << " processed=" << processed << std::endl;
      this->parent().request_stop();
      return;
    }
    last.put(frame->id);
    ++produced;
    send<"AimCommand">(aimer.make(frame->id, solver.solve(*frame)));
  }
};

struct UartSink : tact::Module<Host, tact::Listen<"AimCommand">, tact::InPort<Command, "AimCommand">>
{
  using Module::Module;
  Command last{-1, 0, false};
  int accepted = 0;
  int rejected = 0;
  int correction = 0;
  int received = 0;
  int covered = 0;
  int previous_id = -1;
  void run() override
  {
    const Command * cmd = get<"AimCommand">();
    if (!cmd) return;
    ++received;
    if (previous_id >= 0 && cmd->id > previous_id + 1) covered += cmd->id - previous_id - 1;
    previous_id = cmd->id;
    if (cmd->id <= last.id) return;
    last = *cmd;
    if (cmd->valid)
    {
      correction = cmd->correction;
      ++accepted;
    }
    else
    {
      ++rejected;
    }
    std::cout << "id=" << cmd->id << " correction=" << cmd->correction << " valid=" << cmd->valid
              << " accepted=" << accepted << " invalid=" << rejected << std::endl;
  }
};

struct Event
{
  Frame frame;
  std::optional<int> yaw;
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>>
{
  using Module::Module;
  Event events[4] = {
      {{42, 327, true}, 3},
      {{43, 327, true}, std::nullopt},
      {{44, 327, false}, 5},
      {{44, 327, false}, std::nullopt},
  };
  int tick = 0;
  int count = 4;
  bool cut = false;
  void run() override
  {
    if (cut || tick >= count)
    {
      this->parent().request_stop();
      return;
    }
    const Event & event = events[tick++];
    getComponent<Camera>().replay(event.frame, event.yaw);
  }
};

using Application = tact::Application<Home, Camera, Detector, UartSink, Replay>;

}  // namespace learn_12_replay

#endif
