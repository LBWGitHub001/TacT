#ifndef TACT_EXAMPLES_LEARN_09_SYNC_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_09_SYNC_APPLICATION_HPP

#include <iostream>
#include <optional>

#include "tact/tact.hpp"

namespace learn_09_sync
{
using Host = tact::Application<>;

struct Frame
{
  int id;
};

struct Camera : tact::Device<Host, tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  tact::GlobalWrite<int, "GimbalYaw"> yaw;
  void init() override { InitBus(yaw); }
  void replay(int id, std::optional<int> pose)
  {
    if (pose) yaw.put(tact::Timestamp{*pose == 12 ? 10 : *pose}, *pose);
    send<"RawFrame">(Frame{id});
  }
};

struct Fusion : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">>
{
  using Module::Module;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  int matched = -1;
  int misses = 0;
  int received = 0;
  void init() override { InitBus(yaw); }
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    ++received;
    auto sample = yaw.at(tact::Timestamp{frame->id});
    if (sample)
    {
      matched = *sample->get();
      std::cout << "frame=" << frame->id << " yaw=" << matched << " misses=" << misses << std::endl;
    }
    else
    {
      ++misses;
      std::cout << "frame=" << frame->id << " yaw=invalid misses=" << misses << std::endl;
    }
    if (received >= 2) this->parent().request_stop();
  }
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>>
{
  using Module::Module;
  int tick = 0;
  int limit = 2;
  void run() override
  {
    auto & camera = getComponent<Camera>();
    if (tick == 0)
    {
      camera.yaw.put(tact::Timestamp{10}, 12);
      camera.yaw.put(tact::Timestamp{20}, 20);
      camera.replay(10, std::nullopt);
    }
    else if (tick == 1)
    {
      camera.replay(11, std::nullopt);
    }
    ++tick;
  }
};

using Application = tact::Application<Camera, Fusion, Replay>;

}  // namespace learn_09_sync

#endif
