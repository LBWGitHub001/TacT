#ifndef TACT_EXAMPLES_01_HELLO_APPLICATION_HPP
#define TACT_EXAMPLES_01_HELLO_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_01_hello
{
using Host = tact::Application<>;

/// 一拍只更新一次计数。
struct Heartbeat : tact::Module<Host, tact::Timer<1000>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 10;
  void run() override
  {
    std::cout << "ticks=" << ++ticks << std::endl;
    if (ticks == limit) this->parent().request_stop();
  }
};

/// 由 Application 驱动一个 Module。
struct Application : tact::System<Heartbeat>
{
  Heartbeat heartbeat{*this};
};

} // namespace lesson_01_hello

#endif // TACT_EXAMPLES_01_HELLO_APPLICATION_HPP
