#ifndef TACT_EXAMPLES_34_SHUTDOWN_APPLICATION_HPP
#define TACT_EXAMPLES_34_SHUTDOWN_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace lesson_34_shutdown
{
using Host = tact::Application<>;

/// 倒计时结束后，递归停止等待中的组件。
struct Watchdog : tact::Module<Host, tact::Timer<100>>
{
  using Module::Module;

  int remaining = 100;
  void run() override
  {
    if (--remaining % 10 == 0) std::cout << "remaining_ticks=" << remaining << std::endl;
    if (remaining == 0) this->parent().request_stop();
  }
};

/// 没有外部信号时，停机不应触发业务回调。
struct Idle : tact::Module<Host, tact::Signal>
{
  using Module::Module;
  int calls = 0;
  void run() override { ++calls; }
};

/// 一个定时模块主动停机，另一个模块一直等待外部通知。
struct Application : tact::System<Idle, Watchdog>
{
  Idle idle{*this};
  Watchdog watchdog{*this};
};

} // namespace lesson_34_shutdown

#endif // TACT_EXAMPLES_34_SHUTDOWN_APPLICATION_HPP
