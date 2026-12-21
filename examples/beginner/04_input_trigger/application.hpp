#ifndef TACT_EXAMPLES_04_INPUT_TRIGGER_APPLICATION_HPP
#define TACT_EXAMPLES_04_INPUT_TRIGGER_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace lesson_04_input_trigger
{
using Host = tact::Application<>;

/// 从 7 开始逐拍递增。
struct Source : tact::Module<Host, tact::Timer<100>, tact::OutPort<int, "RawSample">>
{
  using Module::Module;

  int sample = 7;
  void run() override { send<"RawSample">(sample++); }
};

/// 只在有数据时更新结果，保留最近一次有效值。
struct Receiver : tact::Module<Host, tact::Listen<"RawSample">,
                               tact::InPort<int, "RawSample">>
{
  using Module::Module;
  int limit = 100;
  int result = -1;
  void run() override
  {
    if (const auto * input = get<"RawSample">())
    {
      result = *input;
      if ((result - 7) % 10 == 0) std::cout << "received=" << result << std::endl;
      if (result >= 6 + limit) this->parent().request_stop();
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
} // namespace lesson_04_input_trigger

#endif // TACT_EXAMPLES_04_INPUT_TRIGGER_APPLICATION_HPP
