#ifndef REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP

#include "framework/preset/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

struct Application;

/// 检测结果的 1-1 下游，让 Application 端口表闭合。
struct AimModule : tact::Module<
                     Application,
                     tact::InputTrigger,
                     tact::InPort<DetectionList, DetToAim>>
{
  using Base = tact::Module<
    Application,
    tact::InputTrigger,
    tact::InPort<DetectionList, DetToAim>>;

  /// @param parent 装配根
  explicit AimModule(Application & parent);

  DetectionList last{};

  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP
