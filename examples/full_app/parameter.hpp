#ifndef AUTO_AIM_EXAMPLES_FULL_APP_PARAMETER_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_PARAMETER_HPP

#include "tact/tact.hpp"
#include "topics.hpp"

namespace full_app
{

/// 一次性准备：给裁判模式一个 Idle 初值，尚未收到串口时 Router 走自定义客户端。
///
/// `tact::Parameter`，不是 Module。无 Port、无 Trigger、无线程。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct Parameter : tact::Parameter<App>
{
  using Base = tact::Parameter<App>;
  using typename Base::GlobalAccess;

  explicit Parameter(App & app) : Base(app) {}

  void init() override
  {
    this->template publish<RefereeState, RefereeLatest>(RefereeState{Mode::Idle, 0});
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_PARAMETER_HPP
