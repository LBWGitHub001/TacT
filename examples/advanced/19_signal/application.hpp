#ifndef TACT_EXAMPLES_19_SIGNAL_APPLICATION_HPP
#define TACT_EXAMPLES_19_SIGNAL_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_19_signal
{
using Host = tact::Application<>;

/// 收到一次复位信号后结束本次演示。
struct Reset : tact::Module<Host, tact::SignalTrigger>
{
  using Module::Module;
  int count = 0;
  void run() override
  {
    ++count;
    this->parent().request_stop();
  }
};

/// 让一次通知触发一次复位。
struct Application : Host
{
  Reset reset{*this};
};

}  // namespace lesson_19_signal

#endif  // TACT_EXAMPLES_19_SIGNAL_APPLICATION_HPP
