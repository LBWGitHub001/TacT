#ifndef REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP

#include <chrono>

#include "framework/module/module.hpp"
#include "framework/trigger/timer.hpp"
#include "topics.hpp"

namespace param_app
{

struct Application;

/// 计时源：构造期读幅值、频率、偏置，热路径只读这些引用。
struct SourceModule : ckyf::Module<
                        Application,
                        ckyf::Timer<20, std::chrono::milliseconds>,
                        ckyf::OutPort<Sample, SrcToFilt>>
{
  using Base = ckyf::Module<
    Application,
    ckyf::Timer<20, std::chrono::milliseconds>,
    ckyf::OutPort<Sample, SrcToFilt>>;

  /// @param parent 装配根，参数表已载入
  explicit SourceModule(Application & parent);

  void run() override;

  const double & amplitude;
  const double & hertz;
  const double & offset;
  int n = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_SOURCE_MODULE_HPP
