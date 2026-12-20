#ifndef REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "types.hpp"

namespace param_app
{

struct Application;

/// 链尾：打印滤波结果，并在第一帧带上 `init()` 里取出的参数。
struct SinkModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"FilteredSample">>,
                                 tact::InPort<Sample, tact::Topic<"FilteredSample">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"FilteredSample">>,
                            tact::InPort<Sample, tact::Topic<"FilteredSample">>>;
  using ParamBus = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>;

  /// @param parent 装配根
  explicit SinkModule(Application & parent);

  void init() override;
  void run() override;

  ParamBus::ReadOnly parameter_;
  const tact::ParameterValue * name_ = nullptr;
  const tact::ParameterValue * enabled_ = nullptr;
  const tact::ParameterValue * retry_ = nullptr;
  const tact::ParameterValue * radius_ = nullptr;
  const tact::ParameterValue * ids_ = nullptr;
  // 主线程会在工作线程运行期间查询进度。
  std::atomic<int> count{0};
  double last = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
