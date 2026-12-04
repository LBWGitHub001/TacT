#ifndef REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 一阶：`y += r_yaw * (x - y)`。`r_yaw` 来自 `ekf` 段，热路径只读引用。
struct FilterModule : ckyf::Module<
                        Application,
                        ckyf::InputTrigger,
                        ckyf::InPort<Sample, SrcToFilt>,
                        ckyf::OutPort<Sample, FiltToSink>>
{
  using Base = ckyf::Module<
    Application,
    ckyf::InputTrigger,
    ckyf::InPort<Sample, SrcToFilt>,
    ckyf::OutPort<Sample, FiltToSink>>;

  /// @param parent 装配根
  explicit FilterModule(Application & parent);

  void run() override;

  const double & r_yaw;
  double last = 0;
  int runs = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP
