#ifndef REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP

#include <chrono>

#include "framework/module/module.hpp"
#include "framework/trigger/timer.hpp"
#include "topics.hpp"

namespace port_line
{

struct Application;

/// 计时源：Timer 每周期发一个正弦样点。无 Memory。`run()` 里必须写 `this->Trigger::period()`。
struct GenerateModule : ckyf::Module<
                          Application,
                          ckyf::Timer<20, std::chrono::milliseconds>,
                          ckyf::OutPort<Sample, GenToLpf>>
{
  using Module::Module;

  void run() override;

 private:
  int n_ = 0;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP
