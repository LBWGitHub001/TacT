#ifndef TACT_EXAMPLES_20_CUSTOM_TRIGGER_APPLICATION_HPP
#define TACT_EXAMPLES_20_CUSTOM_TRIGGER_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace lesson_20_custom_trigger
{
using Host = tact::Application<>;

/// 每两个外部脉冲唤醒一次，脉冲由同一事件线程顺序提交。
struct PairTrigger : tact::Signal
{
  int pulses = 0;
  /// 累计满一对后通知等待线程。
  void pulse()
  {
    if (++pulses % 2 == 0)
    {
      notify();
    }
  }
};

/// 由成对脉冲驱动。
struct Capture : tact::Module<Host, PairTrigger>
{
  using Module::Module;
  int limit = 10;
  int frames = 0;
  void run() override
  {
    ++frames;
    std::cout << "captures=" << frames << std::endl;
    if (frames == limit) this->parent().request_stop();
  }
};

struct PulseSource : tact::Module<Host, tact::Timer<500>,
                                  tact::Depends<Capture>>
{
  using Module::Module;
  void run() override { getComponent<Capture>().pulse(); }
};

/// 把两个外部脉冲合成一个唤醒事件。
using Application = tact::Application<Capture, PulseSource>;

} // namespace lesson_20_custom_trigger

#endif // TACT_EXAMPLES_20_CUSTOM_TRIGGER_APPLICATION_HPP
