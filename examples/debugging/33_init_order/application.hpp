#ifndef TACT_EXAMPLES_33_INIT_ORDER_APPLICATION_HPP
#define TACT_EXAMPLES_33_INIT_ORDER_APPLICATION_HPP

#include <stdexcept>

#include "tact/tact.hpp"

namespace lesson_33_init_order
{
using Host = tact::Application<>;

/// 只有成功调度才增加计数。
struct Counter : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
  int ticks = 0;
  void run() override { ++ticks; }
};

/// 先触发生命周期异常，再按正确顺序启动。
struct Application : Host
{
  Counter counter{*this};
};

}  // namespace lesson_33_init_order

#endif  // TACT_EXAMPLES_33_INIT_ORDER_APPLICATION_HPP
