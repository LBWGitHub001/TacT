#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_PUMP_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_PUMP_HPP

#include <cstdint>

namespace full_app_str
{

/// 单线程同步推进器：不开线程，按拓扑序走一拍。
///
/// Device 相机的 `spin_once` 为空，这里显式 `run()` 出一帧。
/// InputTrigger 只在门铃前进时 `run`。规划在 Tracker 里 `send`，Selector 合成后 UART 门铃响。
///
/// @tparam App full_app_str::Application
template <typename App>
class SyncPump
{
 public:
  explicit SyncPump(App & app) : app_(app) {}

  /// 一拍：收串口 → 相机出帧 → 全向检测 → Switch 读裁判并调 Router → 前端 → 后端 → 发串口。
  void step()
  {
    app_.uart.run();
    app_.usb0.run();
    app_.usb1.run();
    app_.hik.run();

    advance(app_.omni_det0, g_omni0_);
    advance(app_.omni_det1, g_omni1_);

    advance(app_.camera_switch, g_switch_);
    advance(app_.aim_detector, g_aim_det_);
    advance(app_.buff_detector, g_buff_det_);
    advance(app_.client, g_client_);

    advance(app_.aim_tracker, g_aim_trk_);
    advance(app_.buff_tracker, g_buff_trk_);
    advance(app_.uart, g_uart_);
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
  std::uint64_t g_uart_ = 0;
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_PUMP_HPP
