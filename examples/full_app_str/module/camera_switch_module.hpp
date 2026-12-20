#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_CAMERA_SWITCH_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_CAMERA_SWITCH_MODULE_HPP

#include <atomic>
#include <cstddef>
#include <cstdint>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "types.hpp"

namespace full_app_str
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

/// 出口 → DataFanout mask。bit0 自瞄，bit1 能量机关，bit2 自定义客户端。
inline std::uint64_t mask_for(Route route)
{
  switch (route) {
    case Route::Aim:
      return std::uint64_t{1} << 0;
    case Route::Buff:
      return std::uint64_t{1} << 1;
    case Route::Client:
      return std::uint64_t{1} << 2;
    case Route::None:
      return 0;
  }
  return 0;
}

/// 出口 → DataSelector index。0 自瞄指令，1 能量机关指令。
inline std::size_t cmd_index_for(Route route)
{
  return route == Route::Buff ? std::size_t{1} : std::size_t{0};
}

/// 读裁判 Bus 上的模式标志，把本帧图像、Fanout 控制线和指令 Selector 控制线送出。
///
/// 需要读 GlobalBus，所以自己是 Module；真正一对多 / 多对一是 Router（无 Bus）。
/// Router 无 Trigger，由本 `run()` 同步调用 `parent().image_route.run()`。
/// 没被选中的前端继续 idle。
///
/// @tparam App 上层 App 层组件（须有 `image_route`）
template <typename App>
struct CameraSwitchModule : tact::Module<
                              App,
                              tact::InputTrigger<tact::Topic<"HikToSwitch">>,
                              tact::InPort<ImageFrame, tact::Topic<"HikToSwitch">>,
                              tact::OutPort<ImageFrame, tact::Topic<"SwitchToRoute">>,
                              tact::OutPort<tact::FanoutControl, tact::Topic<"RouteCtrl">>,
                              tact::OutPort<tact::SelectorControl, tact::Topic<"CmdSelCtrl">>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger<tact::Topic<"HikToSwitch">>,
    tact::InPort<ImageFrame, tact::Topic<"HikToSwitch">>,
    tact::OutPort<ImageFrame, tact::Topic<"SwitchToRoute">>,
    tact::OutPort<tact::FanoutControl, tact::Topic<"RouteCtrl">>,
    tact::OutPort<tact::SelectorControl, tact::Topic<"CmdSelCtrl">>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;

  tact::GlobalBus<RefereeState, tact::Topic<"RefereeLatest">> * referee = nullptr;

  std::atomic<int> to_aim{0};
  std::atomic<int> to_buff{0};
  std::atomic<int> to_client{0};
  std::atomic<int> last_route{static_cast<int>(Route::None)};

  explicit CameraSwitchModule(App & app) : Base(app) {}

  void init() override
  {
    CREATE_GLOBAL_BUS(referee);
  }

  void run() override;
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_CAMERA_SWITCH_MODULE_HPP
