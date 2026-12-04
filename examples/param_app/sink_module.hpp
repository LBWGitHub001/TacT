#ifndef REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP

#include <string>
#include <vector>

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 链尾：打印滤波结果，并把 `ekf.outpost` 段的半径、编号打在第一帧上。
struct SinkModule : ckyf::Module<Application, ckyf::InputTrigger, ckyf::InPort<Sample, FiltToSink>>
{
  using Base =
    ckyf::Module<Application, ckyf::InputTrigger, ckyf::InPort<Sample, FiltToSink>>;

  /// @param parent 装配根
  explicit SinkModule(Application & parent);

  void run() override;

  const double & radius;
  const std::vector<int> & ids;
  const int & retry;
  const bool & enabled;
  const std::string & name;
  int count = 0;
  double last = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SINK_MODULE_HPP
