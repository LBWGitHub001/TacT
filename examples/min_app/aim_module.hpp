#ifndef REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

/// 检测结果的 1-1 下游，让 Application 端口表闭合。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct AimModule : refactor::Module<
                     App,
                     refactor::InputTrigger,
                     refactor::InPort<DetectionList, DetToAim>>
{
  using Base =
    refactor::Module<App, refactor::InputTrigger, refactor::InPort<DetectionList, DetToAim>>;
  using Base::Base;

  DetectionList last{};

  void run() override
  {
    const DetectionList * det = this->template get<DetToAim>();
    if (det != nullptr) {
      last = *det;
    }
  }
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_AIM_MODULE_HPP
