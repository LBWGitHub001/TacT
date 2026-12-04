#ifndef REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP

#include <chrono>

#include "framework/preset/module/module.hpp"
#include "framework/preset/trigger/timer.hpp"
#include "params.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 计时源。`parameter_` 是 `GlobalBus<SourceParams, SourceCfg>::ReadOnly`。
struct SourceModule : tact::Module<
                        Application,
                        tact::Timer<20, std::chrono::milliseconds>,
                        tact::OutPort<Sample, SrcToFilt>>
{
  using Base = tact::Module<
    Application,
    tact::Timer<20, std::chrono::milliseconds>,
    tact::OutPort<Sample, SrcToFilt>>;
  using ParamBus = tact::GlobalBus<SourceParams, SourceCfg>;

  /// @param parent 装配根；ParaServer 已经把参数 put 进 Bus
  explicit SourceModule(Application & parent);

  void run() override;

  ParamBus::ReadOnly parameter_;
  int n = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
