#ifndef TACT_EXAMPLES_19_SIGNAL_APPLICATION_HPP
#define TACT_EXAMPLES_19_SIGNAL_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace lesson_19_signal
{
using Host = tact::Application<>;

/// 统计实际处理的复位信号。
struct Reset : tact::Module<Host, tact::Signal>
{
  using Module::Module;
  int limit = 10;
  int count = 0;
  void run() override
  {
    ++count;
    std::cout << "resets=" << count << std::endl;
    if (count == limit) this->parent().request_stop();
  }
};

struct PulseSource : tact::Module<Host, tact::Timer<1000>,
                                  tact::Depends<Reset>>
{
  using Module::Module;
  void run() override { getComponent<Reset>().notify(); }
};

/// 让一次通知触发一次复位。
using Application = tact::Application<Reset, PulseSource>;

} // namespace lesson_19_signal

#endif // TACT_EXAMPLES_19_SIGNAL_APPLICATION_HPP
