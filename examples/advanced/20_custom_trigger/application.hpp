#ifndef TACT_EXAMPLES_20_CUSTOM_TRIGGER_APPLICATION_HPP
#define TACT_EXAMPLES_20_CUSTOM_TRIGGER_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_20_custom_trigger
{
using Host = tact::Application<>;

/// 每两个外部脉冲唤醒一次，脉冲由同一事件线程顺序提交。
struct PairTrigger : tact::SignalTrigger
{
  int pulses = 0;
  /// 累计满一对后通知等待线程。
  void pulse()
  {
    if (++pulses % 2 == 0) {
      notify();
    }
  }
};

/// 由成对脉冲驱动。
struct Capture : tact::Module<Host, PairTrigger>
{
  using Module::Module;
  int frames = 0;
  void run() override
  {
    ++frames;
    this->parent().request_stop();
  }
};

/// 把两个外部脉冲合成一个唤醒事件。
struct Application : Host
{
  Capture capture{*this};
};

}  // namespace lesson_20_custom_trigger

#endif  // TACT_EXAMPLES_20_CUSTOM_TRIGGER_APPLICATION_HPP
