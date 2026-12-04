#ifndef REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP

#include "tact/tact.hpp"
#include "params.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 一阶：`y += r_yaw * (x - y)`。`r_yaw` 来自只读参数 Bus。
struct FilterModule : tact::Module<
                        Application,
                        tact::InputTrigger<SrcToFilt>,
                        tact::InPort<Sample, SrcToFilt>,
                        tact::OutPort<Sample, FiltToSink>>
{
  using Base = tact::Module<
    Application,
    tact::InputTrigger<SrcToFilt>,
    tact::InPort<Sample, SrcToFilt>,
    tact::OutPort<Sample, FiltToSink>>;
  using ParamBus = tact::GlobalBus<EkfParams, EkfCfg>;

  /// @param parent 装配根
  explicit FilterModule(Application & parent);

  void init() override;
  void run() override;

  ParamBus::ReadOnly parameter_;
  double last = 0;
  int runs = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP
