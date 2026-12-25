#ifndef TACT_PROJECTS_01_INFANTRY_AIM_MODULES_STATION_HPP
#define TACT_PROJECTS_01_INFANTRY_AIM_MODULES_STATION_HPP

#include <cstdint>
#include <iostream>
#include <optional>
#include <utility>

#include "../methods/armor.hpp"
#include "../methods/command.hpp"
#include "../types.hpp"

namespace project_01_infantry_aim
{

struct Diagnostic
{
  int boots = 0;
};

struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic>
{
  using Plugin::Plugin;
  void init() override { ++boots; }
};

struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { init_memory<int, "GimbalYaw">(8); }
};

struct Camera : tact::Device<Host, tact::Depends<tact::Parameter<Host>>,
                               tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  tact::GlobalWrite<int, "GimbalYaw"> yaw;
  tact::ParamReader params;
  tact::ParamRef<int> exposure;
  int published = 0;
  void init() override
  {
    InitBus(yaw);
    initParam(params);
    exposure = params.ref<int>("exposure");
  }
  void replay(Frame frame, std::optional<int> angle)
  {
    if (angle) yaw.put(tact::Timestamp{frame.id}, *angle);
    ++published;
    send<"RawFrame">(std::move(frame));
  }
};

using Split = tact::DataFanout<Host, Frame, "RawFrame", "FrameRouteMask", "PreviewFrame",
                               "RecordFrame", "DetectFrame">;

struct Preview : tact::Module<Host, tact::Listen<"PreviewFrame">, tact::InPort<Frame, "PreviewFrame">>
{
  using Module::Module;
  int count = 0;
  void run() override
  {
    if (get<"PreviewFrame">()) ++count;
  }
};

struct Recorder : tact::Module<Host, tact::Listen<"RecordFrame">, tact::InPort<Frame, "RecordFrame">>
{
  using Module::Module;
  int count = 0;
  void run() override
  {
    if (get<"RecordFrame">()) ++count;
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
    if (!sample || !armor_valid(frame.visible, true))
    {
      if (!sample) return std::nullopt;
    }
    if (!frame.visible || !sample) return std::nullopt;
    return armor_offset(frame.pixel, *sample->get());
  }
};

struct Aimer : tact::Process<Detector>
{
  using Process::Process;
  Command make(int id, std::optional<int> offset) const
  {
    const bool ok = offset.has_value();
    return {id, command_correction(offset.value_or(0), ok), ok};
  }
};

struct Detector : tact::Module<Host, tact::Listen<"DetectFrame">, tact::InPort<Frame, "DetectFrame">,
                               tact::OutPort<Command, "AimCommand">>
{
  using Module::Module;
  Solver solver{*this};
  Aimer aimer{*this};
  tact::LocalRW<int, "ProcessedFrame"> last;
  int produced = 0;
  int duplicates = 0;
  void init() override { InitBus(last); }
  void run() override
  {
    const Frame * frame = get<"DetectFrame">();
    if (!frame) return;
    if (frame->id <= last.get_or(-1))
    {
      ++duplicates;
      std::cout << "dedup id=" << frame->id << std::endl;
      this->parent().request_stop();
      return;
    }
    last.put(frame->id);
    ++produced;
    send<"AimCommand">(aimer.make(frame->id, solver.solve(*frame)));
  }
};

struct Uart : tact::Module<Host, tact::Listen<"AimCommand">, tact::InPort<Command, "AimCommand">>
{
  using Module::Module;
  int accepted = 0;
  int rejected = 0;
  int correction = 0;
  void run() override
  {
    const Command * cmd = get<"AimCommand">();
    if (!cmd) return;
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
              << std::endl;
  }
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera, Split, tact::Parameter<Host>>,
                             tact::OutPort<tact::FanoutControl, "FrameRouteMask">>
{
  using Module::Module;
  tact::ParamReader params;
  Event events[4] = {
      {{42, 327, true}, 3, true},
      {{43, 327, true}, 0, false},
      {{44, 327, false}, 5, true},
      {{44, 327, false}, 0, false},
  };
  int tick = 0;
  int count = 4;
  int exposure = 0;
  bool cut = false;
  bool record = true;
  void init() override { initParam(params); }
  void run() override
  {
    exposure = params.get<int>("exposure");
    if (cut || tick >= count)
    {
      this->parent().request_stop();
      return;
    }
    auto & camera = getComponent<Camera>();
    const Event & event = events[tick++];
    camera.replay(event.frame, event.has_yaw ? std::optional<int>{event.yaw} : std::nullopt);
    send<"FrameRouteMask">(tact::FanoutControl{record ? 7u : 5u});
    getComponent<Split>().run();
  }
};

struct Watchdog : tact::Module<Host, tact::Timer<50>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 80;
  void run() override
  {
    if (++ticks >= limit) this->parent().request_stop();
  }
};

}  // namespace project_01_infantry_aim

#endif
