#ifndef REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "params.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 链尾：打印滤波结果，并在第一帧带上参数 Bus 里的名字、半径和编号。
struct SinkModule : tact::Module<Application, tact::InputTrigger<FiltToSink>, tact::InPort<Sample, FiltToSink>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<FiltToSink>, tact::InPort<Sample, FiltToSink>>;
  using EkfBus = tact::GlobalBus<EkfParams, EkfCfg>;
  using AppBus = tact::GlobalBus<AppParams, AppCfg>;

  /// @param parent 装配根
  explicit SinkModule(Application & parent);

  void init() override;
  void run() override;

  EkfBus::ReadOnly ekf_;
  AppBus::ReadOnly app_;
  // 主线程会在工作线程运行期间查询进度。
  std::atomic<int> count{0};
  double last = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
