#ifndef TACT_EXAMPLES_15_FANOUT_APPLICATION_HPP
#define TACT_EXAMPLES_15_FANOUT_APPLICATION_HPP

#include <cstdint>
#include <iostream>
#include <string>

#include "tact/tact.hpp"

namespace lesson_15_fanout
{
using Host = tact::Application<>;

using Split = tact::DataFanout<Host, int, "RawFrame", "FrameRouteMask", "PreviewFrame",
                               "RecordFrame">;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Preview : tact::Module<Host, tact::Listen<"PreviewFrame">,
                              tact::InPort<int, "PreviewFrame">>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    const auto * input = get<"PreviewFrame">();
    if (!input) return;
    result = *input;
    std::cout << "preview=" + std::to_string(result) + "\n" << std::flush;
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Recorder : tact::Module<Host, tact::Listen<"RecordFrame">,
                               tact::InPort<int, "RecordFrame">>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    const auto * input = get<"RecordFrame">();
    if (!input) return;
    result = *input;
    std::cout << "record=" + std::to_string(result) + "\n" << std::flush;
  }
};

struct FrameSource
    : tact::Module<Host, tact::Timer<475>, tact::OutPort<int, "RawFrame">,
                   tact::OutPort<tact::FanoutControl, "FrameRouteMask">>
{
  FrameSource(Host & host, Split & split) : Module(host), split(split) {}

  Split & split;
  int frame = 0;
  int limit = 10;
  void run() override
  {
    if (frame == 2 * limit)
    {
      this->parent().request_stop();
      return;
    }
    ++frame;
    send<"RawFrame">(int{frame});
    const std::uint64_t mask = frame % 2 ? 1 : 2;
    send<"FrameRouteMask">(tact::FanoutControl{mask});
    split.run();
  }
};

/// 改变掩码让两路分别接收不同帧。
struct Application : Host
{
  Split split{*this};
  Preview preview{*this};
  Recorder recorder{*this};
  FrameSource driver{*this, split};
};

static_assert(tact::check_application<FrameSource, Split, Preview, Recorder>());
} // namespace lesson_15_fanout

#endif // TACT_EXAMPLES_15_FANOUT_APPLICATION_HPP
