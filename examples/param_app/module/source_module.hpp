#ifndef REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP

#include <chrono>

#include "tact/tact.hpp"
#include "types.hpp"

namespace param_app
{

struct Application;

/// 计时源。参数在 `init()` 里从参数表取出并记下引用。
struct SourceModule : tact::Module<
                        Application,
                        tact::Timer<20, std::chrono::milliseconds>,
                        tact::OutPort<Sample, tact::Topic<"SrcToFilt">>>
{
  using Base = tact::Module<
    Application,
    tact::Timer<20, std::chrono::milliseconds>,
    tact::OutPort<Sample, tact::Topic<"SrcToFilt">>>;
  using ParamBus = tact::GlobalBus<tact::ParamTable, tact::Topic<"ParamTopic">>;

  /// @param parent 装配根；Parameter 在 init 里把表 put 进 Bus
  explicit SourceModule(Application & parent);

  void init() override;
  void run() override;

  ParamBus::ReadOnly parameter_;
  const tact::ParameterValue * amplitude_ = nullptr;
  const tact::ParameterValue * hertz_ = nullptr;
  const tact::ParameterValue * offset_ = nullptr;
  int n = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
