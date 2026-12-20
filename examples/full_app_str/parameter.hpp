#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_PARAMETER_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_PARAMETER_HPP

#include "tact/tact.hpp"
#include "module/types.hpp"

namespace full_app_str
{

/// 一次性准备：给裁判模式一个 Idle 初值，尚未收到串口时 Router 走自定义客户端。
///
/// `tact::Initial`，不是参数 Module。无 Port、无 Trigger、无线程。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct RefereeSeed : tact::Initial<App>
{
  using Base = tact::Initial<App>;
  using typename Base::GlobalAccess;

  explicit RefereeSeed(App & app) : Base(app) {}

  void init() override
  {
    this->template init_memory<RefereeState, tact::Topic<"RefereeLatest">>(RefereeState{Mode::Idle, 0});
  }
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_PARAMETER_HPP
