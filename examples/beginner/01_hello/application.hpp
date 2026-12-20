#ifndef TACT_EXAMPLES_01_HELLO_APPLICATION_HPP
#define TACT_EXAMPLES_01_HELLO_APPLICATION_HPP

#include "tact/tact.hpp"

namespace lesson_01_hello
{
using Host = tact::Application<>;

/// 一拍只更新一次计数。
struct Heartbeat : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  int ticks = 0;
  void run() override { ++ticks; }
};

/// 由 Application 驱动一个 Module。
struct Application : Host
{
  Heartbeat heartbeat{*this};
};

}  // namespace lesson_01_hello

#endif  // TACT_EXAMPLES_01_HELLO_APPLICATION_HPP
