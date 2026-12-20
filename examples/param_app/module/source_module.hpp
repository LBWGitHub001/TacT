#ifndef REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP

#include <chrono>

#include "tact/tact.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 计时源。`parameter_` 是整张参数表的只读总线。
struct SourceModule : tact::Module<
                        Application,
                        tact::Timer<20, std::chrono::milliseconds>,
                        tact::OutPort<Sample, SrcToFilt>>
{
  using Base = tact::Module<
    Application,
    tact::Timer<20, std::chrono::milliseconds>,
    tact::OutPort<Sample, SrcToFilt>>;
  using ParamBus = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>;

  /// @param parent 装配根；Parameter 在 init 里把表 put 进 Bus
  explicit SourceModule(Application & parent);

  void init() override;
  void run() override;

  ParamBus::ReadOnly parameter_;
  int n = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
