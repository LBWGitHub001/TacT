#ifndef TACT_EXAMPLES_08_LOCAL_BUS_APPLICATION_HPP
#define TACT_EXAMPLES_08_LOCAL_BUS_APPLICATION_HPP

#include <iostream>

#include "tact/tact.hpp"

namespace lesson_08_local_bus
{
using Host = tact::Application<>;

using State = tact::LocalBus<int, tact::Topic<"TrackCount">>;
struct Tracker;
/// 过程与所属模块访问同一局部槽。
struct Count : tact::Process<Tracker>
{
  using Process::Process;
  State * state = nullptr;
  void init() override { InitBus(state); }
  void run() override { state->put(state->get_or(0) + 1); }
};

/// 局部槽的生命周期由本模块管理。
struct Tracker : tact::Module<Host, tact::Timer<500>>
{
  using Module::Module;
  State * state = nullptr;
  Count count{*this};
  void init() override { InitBus(state); }
  int limit = 20;
  void run() override
  {
    count.run();
    std::cout << "count=" << state->value() << std::endl;
    if (state->value() == limit) this->parent().request_stop();
  }
};

/// 让过程更新模块持有的局部计数。
struct Application : Host
{
  Tracker tracker{*this};
};

} // namespace lesson_08_local_bus

#endif // TACT_EXAMPLES_08_LOCAL_BUS_APPLICATION_HPP
