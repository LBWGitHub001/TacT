#ifndef REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 链尾：打印滤波结果，并在第一帧带上参数表里的名字、半径和编号。
struct SinkModule : tact::Module<Application, tact::InputTrigger<FiltToSink>, tact::InPort<Sample, FiltToSink>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<FiltToSink>, tact::InPort<Sample, FiltToSink>>;
  using ParamBus = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>;

  /// @param parent 装配根
  explicit SinkModule(Application & parent);

  void init() override;
  void run() override;

  ParamBus::ReadOnly parameter_;
  // 主线程会在工作线程运行期间查询进度。
  std::atomic<int> count{0};
  double last = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
