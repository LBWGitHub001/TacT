#ifndef TACT_EXAMPLES_LEARN_01_FIRST_RUN_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_01_FIRST_RUN_APPLICATION_HPP

#include <iostream>
#include <thread>

#include "tact/tact.hpp"

namespace learn_01_first_run
{
using Host = tact::Application<>;

/// 框架为该模块启动一条线程。Timer 到期后调用 run，而不是 main。
struct Heartbeat : tact::Module<Host, tact::Timer<1000>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 10;
  void init() override
  {
    std::cout << "phase=init component=Heartbeat" << std::endl;
  }
  void run() override
  {
    ++ticks;
    std::cout << "phase=run ticks=" << ticks << " thread=" << std::this_thread::get_id()
              << std::endl;
    if (ticks == limit)
    {
      std::cout << "phase=stop ticks=" << ticks << std::endl;
      this->parent().request_stop();
    }
  }
};

using Application = tact::Application<Heartbeat>;

}  // namespace learn_01_first_run

#endif
