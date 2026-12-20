#ifndef TACT_EXAMPLES_15_FANOUT_APPLICATION_HPP
#define TACT_EXAMPLES_15_FANOUT_APPLICATION_HPP

#include <cstdint>

#include "tact/tact.hpp"

namespace lesson_15_fanout
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Camera : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"RawFrame">>>
{
  using Module::Module;
  int frame = 0;

  void run() override
  {
    this->Port::send<tact::Topic<"RawFrame">>(frame + 1);
    ++frame;
  }
};

/// 最低位控制预览，次低位控制录像。
struct Policy : tact::Module<Host, tact::SelfTrigger,
                             tact::OutPort<tact::FanoutControl, tact::Topic<"FrameRouteMask">>>
{
  using Module::Module;
  std::uint64_t mask = 1;
  void run() override
  {
    this->Port::send<tact::Topic<"FrameRouteMask">>(tact::FanoutControl{mask});
  }
};
using Split = tact::DataFanout<Host, int, tact::Topic<"RawFrame">, tact::Topic<"FrameRouteMask">,
                               tact::Topic<"PreviewFrame">, tact::Topic<"RecordFrame">>;
/// 只在有数据时更新结果，保留最近一次有效值。
struct Preview
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"PreviewFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"PreviewFrame">>()) {
      result = *input;
    }
  }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Recorder
    : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, tact::Topic<"RecordFrame">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"RecordFrame">>()) {
      result = *input;
    }
  }
};

/// 改变掩码让两路分别接收不同帧。
struct Application : Host
{
  Camera camera{*this};
  Policy policy{*this};
  Split split{*this};
  Preview preview{*this};
  Recorder recorder{*this};
};

static_assert(tact::check_application<Camera, Policy, Split, Preview, Recorder>());
}  // namespace lesson_15_fanout

#endif  // TACT_EXAMPLES_15_FANOUT_APPLICATION_HPP
