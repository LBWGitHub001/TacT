#ifndef AUTO_AIM_EXAMPLES_FULL_APP_APPLICATION_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_APPLICATION_HPP

#include "aim_detector_module.hpp"
#include "aim_tracker_module.hpp"
#include "buff_detector_module.hpp"
#include "buff_tracker_module.hpp"
#include "camera_switch_module.hpp"
#include "client_module.hpp"
#include "config.hpp"
#include "hik_camera.hpp"
#include "omni_det_module.hpp"
#include "tact/tact.hpp"
#include "uart_module.hpp"
#include "usb_camera.hpp"

namespace full_app
{

/// 装配根。按层级分工：
///
/// - Initial `Config`：裁判模式初值 Idle
/// - Device 相机：SDK 风格自持线程，框架不 spin
/// - Module `Uart`：Timer，因为要写 GlobalBus
/// - Module `CameraSwitch`：读裁判 Bus，每帧只送三个出口之一（需要 Bus，所以不是 Router）
/// - Module 检测 / 跟踪：InputTrigger，内含 Process（检测算法、FSM、全向决策、规划）
///
/// 主链：HikCamera → CameraSwitch → Aim | Buff | Client
///       AimDetector → AimTracker（Track / Decide / Plan）→ GlobalBus Command → UART
///       BuffDetector → BuffTracker（Track / Plan）→ 同一 Command 槽
/// 全向：UsbCamera → OmniDet → GlobalBus；AimTracker 内 DecideProcess 取最新值
struct Application : tact::Application<>
{
  FakeClock clock;

  Config config;
  HikCamera hik;
  UsbCamera<Usb0ToDet, 0> usb0;
  UsbCamera<Usb1ToDet, 1> usb1;
  UartModule<Application> uart;
  CameraSwitchModule<Application> camera_switch;
  AimDetectorModule<Application> aim_detector;
  BuffDetectorModule<Application> buff_detector;
  ClientModule<Application> client;
  AimTrackerModule<Application> aim_tracker;
  BuffTrackerModule<Application> buff_tracker;
  OmniDetModule<Application, Usb0ToDet, Omni0Latest, 0> omni_det0;
  OmniDetModule<Application, Usb1ToDet, Omni1Latest, 1> omni_det1;

  Application()
      : config(*this),
        hik(*this),
        usb0(*this),
        usb1(*this),
        uart(*this),
        camera_switch(*this),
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
    HikCamera,
    UsbCamera<Usb0ToDet, 0>,
    UsbCamera<Usb1ToDet, 1>,
    CameraSwitchModule<Application>,
    AimDetectorModule<Application>,
    BuffDetectorModule<Application>,
    ClientModule<Application>,
    AimTrackerModule<Application>,
    BuffTrackerModule<Application>,
    OmniDetModule<Application, Usb0ToDet, Omni0Latest, 0>,
    OmniDetModule<Application, Usb1ToDet, Omni1Latest, 1>>(),
  "full_app 端口必须 1-1");

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_APPLICATION_HPP
