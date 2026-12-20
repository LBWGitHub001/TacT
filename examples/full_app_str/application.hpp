#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_APPLICATION_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_APPLICATION_HPP

#include "module/aim_detector_module.hpp"
#include "module/aim_tracker_module.hpp"
#include "module/buff_detector_module.hpp"
#include "module/buff_tracker_module.hpp"
#include "module/camera_switch_module.hpp"
#include "module/client_module.hpp"
#include "module/hik_camera.hpp"
#include "module/omni_det_module.hpp"
#include "module/uart_module.hpp"
#include "module/usb_camera.hpp"
#include "parameter.hpp"
#include "tact/tact.hpp"

namespace full_app_str
{

/// 装配根。按层级分工：
///
/// - RefereeSeed：裁判模式初值 Idle
/// - Device 相机：SDK 风格自持线程，框架不 spin
/// - Module `Uart`：`InputTrigger<tact::Topic<"CmdToUart">>` 听指令；同一拍收上行、发下行
/// - Module `CameraSwitch`：读裁判 Bus 的模式标志，送 Fanout / Selector 控制线
/// - Router `image_route`：按 mask 把图像分到自瞄 / 能量机关 / 自定义客户端
/// - Router `cmd_route`：按 index 把自瞄 / 能量机关指令合成一路给 UART
/// - Module 检测 / 跟踪：InputTrigger，内含 Process（检测算法、FSM、全向决策、规划）
///
/// 主链：HikCamera → CameraSwitch → DataFanout → Aim | Buff | Client
///       AimDetector → AimTracker（Track / Decide / Plan）→ DataSelector → UART
///       BuffDetector → BuffTracker（Track / Plan）→ 同一 Selector
/// 全向：UsbCamera → OmniDet → GlobalBus；AimTracker 内 DecideProcess 取最新值
struct Application : tact::Application<>
{
  using ImageRoute = tact::DataFanout<
    Application,
    ImageFrame,
    tact::Topic<"SwitchToRoute">,
    tact::Topic<"RouteCtrl">,
    tact::Topic<"SwitchToAim">,
    tact::Topic<"SwitchToBuff">,
    tact::Topic<"SwitchToClient">>;
  using CmdRoute = tact::DataSelector<
    Application,
    Command,
    tact::Topic<"CmdToUart">,
    tact::Topic<"CmdSelCtrl">,
    tact::Topic<"AimToUart">,
    tact::Topic<"BuffToUart">>;

  FakeClock clock;

  RefereeSeed<Application> referee_seed;
  HikCamera<Application> hik;
  UsbCamera<Application, tact::Topic<"Usb0ToDet">, 0> usb0;
  UsbCamera<Application, tact::Topic<"Usb1ToDet">, 1> usb1;
  Uart<Application> uart;
  CameraSwitchModule<Application> camera_switch;
  ImageRoute image_route;
  CmdRoute cmd_route;
  AimDetectorModule<Application> aim_detector;
  BuffDetectorModule<Application> buff_detector;
  ClientModule<Application> client;
  AimTrackerModule<Application> aim_tracker;
  BuffTrackerModule<Application> buff_tracker;
  OmniDetModule<Application, tact::Topic<"Usb0ToDet">, tact::Topic<"Omni0Latest">, 0> omni_det0;
  OmniDetModule<Application, tact::Topic<"Usb1ToDet">, tact::Topic<"Omni1Latest">, 1> omni_det1;

  Application()
      : referee_seed(*this),
        hik(*this),
        usb0(*this),
        usb1(*this),
        uart(*this),
        camera_switch(*this),
        image_route(*this),
        cmd_route(*this),
        aim_detector(*this),
        buff_detector(*this),
        client(*this),
        aim_tracker(*this),
        buff_tracker(*this),
        omni_det0(*this),
        omni_det1(*this)
  {}

  /// 相机与串口共用假时钟（线程测试）：相机每帧推进，串口按时钟提前下发 IMU。
  void use_shared_clock()
  {
    hik.attach_clock(clock);
    uart.attach_clock(clock);
  }
};

static_assert(
  tact::check_application<
    HikCamera<Application>,
    UsbCamera<Application, tact::Topic<"Usb0ToDet">, 0>,
    UsbCamera<Application, tact::Topic<"Usb1ToDet">, 1>,
    Uart<Application>,
    CameraSwitchModule<Application>,
    Application::ImageRoute,
    Application::CmdRoute,
    AimDetectorModule<Application>,
    BuffDetectorModule<Application>,
    ClientModule<Application>,
    AimTrackerModule<Application>,
    BuffTrackerModule<Application>,
    OmniDetModule<Application, tact::Topic<"Usb0ToDet">, tact::Topic<"Omni0Latest">, 0>,
    OmniDetModule<Application, tact::Topic<"Usb1ToDet">, tact::Topic<"Omni1Latest">, 1>>(),
  "full_app_str 端口必须 1-1");

template <typename App>
void CameraSwitchModule<App>::run()
{
  const ImageFrame * frame = this->Port::template get<tact::Topic<"HikToSwitch">>();
  if (frame == nullptr) {
    return;
  }
  const Mode mode = get_latest(referee).value_or(RefereeState{}).mode;
  const Route route = route_for(mode);
  switch (route) {
    case Route::Aim:
      to_aim.fetch_add(1);
      break;
    case Route::Buff:
      to_buff.fetch_add(1);
      break;
    case Route::Client:
      to_client.fetch_add(1);
      break;
    case Route::None:
      break;
  }
  last_route.store(static_cast<int>(route));
  this->Port::template send<tact::Topic<"RouteCtrl">>(tact::FanoutControl{mask_for(route)});
  this->Port::template send<tact::Topic<"CmdSelCtrl">>(tact::SelectorControl{cmd_index_for(route)});
  this->Port::template send<tact::Topic<"SwitchToRoute">>(this->Port::template handle<tact::Topic<"HikToSwitch">>());
  this->parent().image_route.run();
}

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_APPLICATION_HPP
