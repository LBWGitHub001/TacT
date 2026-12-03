#ifndef REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP

#include <chrono>

#include "framework/module/module.hpp"
#include "framework/trigger/timer.hpp"
#include "topics.hpp"

namespace port_line
{

struct Application;

/// 计时源：Timer 每周期发一个正弦样点。无 Memory。
struct GenerateModule : refactor::Module<
                          Application,
                          refactor::Timer<std::chrono::milliseconds>,
                          refactor::OutPort<Sample, GenToLpf>>
{
  using Base = refactor::Module<
    Application,
    refactor::Timer<std::chrono::milliseconds>,
    refactor::OutPort<Sample, GenToLpf>>;

  /// @param parent 装配根
  explicit GenerateModule(Application & parent);

  void run() override;

 private:
  int n_ = 0;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP
