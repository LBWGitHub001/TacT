#ifndef REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace param_app
{

struct Application;

/// 一阶：`y += r_yaw * (x - y)`。`r_yaw` 在 `init()` 里从参数表取出。
struct FilterModule : tact::Module<Application, tact::Listen<"RawSample">,
                                   tact::InPort<Sample, "RawSample">,
                                   tact::OutPort<Sample, "FilteredSample">>
{
  using Base = tact::Module<Application, tact::Listen<"RawSample">,
                            tact::InPort<Sample, "RawSample">,
                            tact::OutPort<Sample, "FilteredSample">>;
  using ParamBus = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>;

  /// @param parent 装配根
  explicit FilterModule(Application & parent);

  void init() override;
  void run() override;

  ParamBus::ReadOnly parameter_;
  const tact::ParameterValue * r_yaw_ = nullptr;
  double last = 0;
  int runs = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_FILTER_MODULE_HPP
