#ifndef TACT_EXAMPLES_LEARN_S3_VALIDITY_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_S3_VALIDITY_APPLICATION_HPP

#include <iostream>
#include <optional>
#include "tact/tact.hpp"

namespace learn_s3_validity
{
using Host = tact::Application<>;

struct Frame
{
  int id;
  bool visible;
};

struct Camera : tact::Device<Host, tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  tact::GlobalWrite<int, "GimbalYaw"> yaw;
  void init() override { InitBus(yaw); }
  void replay(Frame frame, std::optional<int> pose)
  {
    if (pose) yaw.put(tact::Timestamp{frame.id}, *pose);
    send<"RawFrame">(frame);
  }
};

struct Fusion : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">,
                             tact::OutPort<int, "Result">>
{
  using Module::Module;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  tact::LocalRW<int, "ProcessedFrame"> last;
  int valid = 0;
  int invalid = 0;
  int duplicates = 0;
  void init() override
  {
    InitBus(yaw);
    InitBus(last);
  }
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    if (frame->id <= last.get_or(-1))
    {
      ++duplicates;
      std::cout << "dedup id=" << frame->id << std::endl;
      this->parent().request_stop();
      return;
    }
    last.put(frame->id);
    auto pose = yaw.at(tact::Timestamp{frame->id});
    const bool ok = pose && frame->visible;
    if (ok) ++valid;
    else ++invalid;
    send<"Result">(ok ? *pose->get() : -1);
    std::cout << "id=" << frame->id << " valid=" << ok << " valid_n=" << valid
              << " invalid_n=" << invalid << std::endl;
  }
};

struct Sink : tact::Module<Host, tact::Listen<"Result">, tact::InPort<int, "Result">>
{
  using Module::Module;
  int received = 0;
  void run() override
  {
    if (get<"Result">()) ++received;
  }
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>>
{
  using Module::Module;
  int tick = 0;
  void run() override
  {
    auto & camera = getComponent<Camera>();
    switch (tick++)
    {
    case 0: camera.replay({10, true}, 12); break;
    case 1: camera.replay({11, true}, std::nullopt); break;
    case 2: camera.replay({12, false}, 5); break;
    default:
      camera.replay({12, false}, std::nullopt);
      break;
    }
  }
};

using Application = tact::Application<Camera, Fusion, Replay, Sink>;
}  // namespace learn_s3_validity
#endif
