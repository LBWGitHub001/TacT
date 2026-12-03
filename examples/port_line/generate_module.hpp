#ifndef REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP

#include "framework/module/module.hpp"
#include "framework/trigger/timer.hpp"
#include "topics.hpp"

namespace port_line
{

struct Application;

/// 计时源：Timer 每周期发一个正弦样点。无 Memory。
struct GenerateModule : ckyf::Module<
                          Application,
                          ckyf::Timer<20,std::milli>,
                          ckyf::OutPort<Sample, GenToLpf>>
{
  using Base = ckyf::Module<
    Application,
    ckyf::Timer<20>,
    ckyf::OutPort<Sample, GenToLpf>>;

  /// @param parent 装配根
  explicit GenerateModule(Application & parent);

  void run() override;

 private:
  int n_ = 0;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_GENERATE_MODULE_HPP
