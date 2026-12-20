#ifndef REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace min_app
{

struct Application;

/// 检测结果的 1-1 下游，让 Application 端口表闭合。
struct AimModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"ArmorObservations">>,
                                tact::InPort<DetectionList, tact::Topic<"ArmorObservations">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"ArmorObservations">>,
                            tact::InPort<DetectionList, tact::Topic<"ArmorObservations">>>;

  /// @param parent 装配根
  explicit AimModule(Application & parent);

  DetectionList last{};

  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP
