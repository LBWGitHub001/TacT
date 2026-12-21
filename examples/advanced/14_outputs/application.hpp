#ifndef TACT_EXAMPLES_14_OUTPUTS_APPLICATION_HPP
#define TACT_EXAMPLES_14_OUTPUTS_APPLICATION_HPP

#include <iostream>
#include <string>

#include "tact/tact.hpp"

namespace lesson_14_outputs
{
using Host = tact::Application<>;

/// 显式发布两份帧号，两个下游分别消费。
struct Camera
    : tact::Module<Host, tact::Timer<900>, tact::OutPort<int, "PreviewFrame">,
                   tact::OutPort<int, "RecordFrame">>
{
  using Module::Module;

  int limit = 10;
  int frame = 42;
  void run() override
  {
    if (frame == 42 + limit)
    {
      this->parent().request_stop();
      return;
    }
    send<"PreviewFrame">(int{frame});
    send<"RecordFrame">(frame++);
  }
};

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

/// 分别向显示和录像端发送同一帧号。
struct Application : Host
{
  Camera camera{*this};
  Preview preview{*this};
  Recorder recorder{*this};
};

static_assert(tact::check_application<Camera, Preview, Recorder>());
} // namespace lesson_14_outputs

#endif // TACT_EXAMPLES_14_OUTPUTS_APPLICATION_HPP
