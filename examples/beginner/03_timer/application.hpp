#ifndef TACT_EXAMPLES_03_TIMER_APPLICATION_HPP
#define TACT_EXAMPLES_03_TIMER_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_03_timer
{
using Host = tact::Application<>;

/// 运行在线程中，第三拍请求整棵树停止。
struct Metronome : tact::Module<Host, tact::Timer<10>>
{
  using Module::Module;
  int ticks = 0;
  void run() override
  {
    if (++ticks == 3) {
      this->parent().request_stop();
    }
  }
};

/// 让 Timer 唤醒模块三次后主动退出。
struct Application : Host
{
  Metronome clock{*this};
};

}  // namespace lesson_03_timer

#endif  // TACT_EXAMPLES_03_TIMER_APPLICATION_HPP
