#ifndef AUTO_AIM_EXAMPLES_FULL_APP_CAMERA_SWITCH_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_CAMERA_SWITCH_MODULE_HPP

#include <atomic>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "topics.hpp"

namespace full_app
{

/// Mode → 出口。
inline Route route_for(Mode mode)
{
  switch (mode) {
    case Mode::AutoAim:
      return Route::Aim;
    case Mode::SmallBuff:
    case Mode::BigBuff:
      return Route::Buff;
    case Mode::Idle:
      return Route::Client;
  }
  return Route::Client;
}

/// 数据选择输出器。不是广播：每帧只 send 三个出口中的一个，由裁判 / 操作手模式决定。
/// 没被选中的前端 InputTrigger 继续 idle。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct CameraSwitchModule : tact::Module<
                              App,
                              tact::InputTrigger<HikToSwitch>,
                              tact::InPort<ImageFrame, HikToSwitch>,
                              tact::OutPort<ImageFrame, SwitchToAim>,
                              tact::OutPort<ImageFrame, SwitchToBuff>,
                              tact::OutPort<ImageFrame, SwitchToClient>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger<HikToSwitch>,
    tact::InPort<ImageFrame, HikToSwitch>,
    tact::OutPort<ImageFrame, SwitchToAim>,
    tact::OutPort<ImageFrame, SwitchToBuff>,
    tact::OutPort<ImageFrame, SwitchToClient>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;

  tact::GlobalBus<RefereeState, RefereeLatest> * referee = nullptr;

  std::atomic<int> to_aim{0};
  std::atomic<int> to_buff{0};
  std::atomic<int> to_client{0};
  std::atomic<int> last_route{static_cast<int>(Route::None)};

  explicit CameraSwitchModule(App & app) : Base(app) {}

  void init() override
  {
    referee = &this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>();
  }

  void run() override
  {
    const ImageFrame * frame = this->Port::template get<HikToSwitch>();
    if (frame == nullptr) {
      return;
    }
    const Mode mode = get_latest(referee).value_or(RefereeState{}).mode;
    const Route route = route_for(mode);
    switch (route) {
      case Route::Aim:
        this->Port::template send<SwitchToAim>(*frame);
        to_aim.fetch_add(1);
        break;
      case Route::Buff:
        this->Port::template send<SwitchToBuff>(*frame);
        to_buff.fetch_add(1);
        break;
      case Route::Client:
        this->Port::template send<SwitchToClient>(*frame);
        to_client.fetch_add(1);
        break;
      case Route::None:
        break;
    }
    last_route.store(static_cast<int>(route));
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_CAMERA_SWITCH_MODULE_HPP
