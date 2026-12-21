#ifndef TACT_EXAMPLES_03_TIMER_APPLICATION_HPP
#define TACT_EXAMPLES_03_TIMER_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace lesson_03_timer
{
using Host = tact::Application<>;

/// 运行在线程中，达到目标拍数后停机。
struct Metronome : tact::Module<Host, tact::Timer<100>>
{
  using Module::Module;
  int limit = 100;
  int ticks = 0;
  void run() override
  {
    if (++ticks % 10 == 0) std::cout << "ticks=" << ticks << std::endl;
    if (ticks == limit)
    {
      this->parent().request_stop();
    }
  }
};

/// 让 Timer 唤醒模块并定期报告拍数。
struct Application : tact::System<Metronome>
{
  Metronome clock{*this};
};

} // namespace lesson_03_timer

#endif // TACT_EXAMPLES_03_TIMER_APPLICATION_HPP
