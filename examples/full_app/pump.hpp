#ifndef AUTO_AIM_EXAMPLES_FULL_APP_PUMP_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_PUMP_HPP

#include <cstdint>

namespace full_app
{

/// 单线程同步推进器：不开线程，按拓扑序走一拍。
///
/// 严格模拟 InputTrigger 的语义：只有输入门铃（generation）前进过的 Module 才 run。
/// GimbalController 是接续：任一 Tracker 跑完后紧接着同线程 run。
/// 自触发的相机 / 串口 / 决策每拍各 run 一次。
///
/// @tparam App full_app::Application
template <typename App>
class SyncPump
{
 public:
  explicit SyncPump(App & app) : app_(app) {}

  /// 一拍：收串口 → 相机出帧 → 全向 → 分流 → 前端 → 后端 → 云台 → 发串口。
  void step()
  {
    app_.uart.run();
    app_.usb0.run();
    app_.usb1.run();
    app_.hik.run();

    advance(app_.omni_det0, g_omni0_);
    advance(app_.omni_det1, g_omni1_);
    app_.omni_decider.run();

    advance(app_.camera_switch, g_switch_);
    advance(app_.aim_detector, g_aim_det_);
    advance(app_.buff_detector, g_buff_det_);
    advance(app_.client, g_client_);

    const bool aim = advance(app_.aim_tracker, g_aim_trk_);
    const bool buff = advance(app_.buff_tracker, g_buff_trk_);
    if (aim || buff) {
      app_.gimbal.run();
    }
    app_.uart.run();
  }

 private:
  template <typename Mod>
  static bool advance(Mod & mod, std::uint64_t & last)
  {
    const std::uint64_t g = mod.input_generation();
    if (g == last) {
      return false;
    }
    last = g;
    mod.run();
    return true;
  }

  App & app_;
  std::uint64_t g_switch_ = 0;
  std::uint64_t g_aim_det_ = 0;
  std::uint64_t g_buff_det_ = 0;
  std::uint64_t g_client_ = 0;
  std::uint64_t g_aim_trk_ = 0;
  std::uint64_t g_buff_trk_ = 0;
  std::uint64_t g_omni0_ = 0;
  std::uint64_t g_omni1_ = 0;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_PUMP_HPP
