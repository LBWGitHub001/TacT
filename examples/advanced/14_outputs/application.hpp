#ifndef TACT_EXAMPLES_14_OUTPUTS_APPLICATION_HPP
#define TACT_EXAMPLES_14_OUTPUTS_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_14_outputs
{
using Host = tact::Application<>;

/// 显式发布两份帧号，两个下游分别消费。
struct Camera
    : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"PreviewFrame">>,
                   tact::OutPort<int, tact::Topic<"RecordFrame">>>
{
  using Module::Module;

  void run() override
  {
    this->Port::send<tact::Topic<"PreviewFrame">>(42);
    this->Port::send<tact::Topic<"RecordFrame">>(42);
  }
};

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

/// 分别向显示和录像端发送同一帧号。
struct Application : Host
{
  Camera camera{*this};
  Preview preview{*this};
  Recorder recorder{*this};
};

static_assert(tact::check_application<Camera, Preview, Recorder>());
}  // namespace lesson_14_outputs

#endif  // TACT_EXAMPLES_14_OUTPUTS_APPLICATION_HPP
