#ifndef TACT_EXAMPLES_04_INPUT_TRIGGER_APPLICATION_HPP
#define TACT_EXAMPLES_04_INPUT_TRIGGER_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_04_input_trigger
{
using Host = tact::Application<>;

/// 产生一个可复现的样本。
struct Source : tact::Module<Host, tact::Timer<10>, tact::OutPort<int, tact::Topic<"RawSample">>>
{
  using Module::Module;

  void run() override { this->Port::send<tact::Topic<"RawSample">>(7); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::InputTrigger<tact::Topic<"RawSample">>,
                               tact::InPort<int, tact::Topic<"RawSample">>>
{
  using Module::Module;
  int result = -1;
  void run() override
  {
    if (const auto * input = this->Port::get<tact::Topic<"RawSample">>()) {
      result = *input;
      this->parent().request_stop();
    }
  }
};

/// 让接收线程等待新样本。
struct Application : Host
{
  Source source{*this};
  Receiver receiver{*this};
};

static_assert(tact::check_application<Source, Receiver>());
}  // namespace lesson_04_input_trigger

#endif  // TACT_EXAMPLES_04_INPUT_TRIGGER_APPLICATION_HPP
