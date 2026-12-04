#ifndef AUTO_AIM_EXAMPLES_FULL_APP_APPLICATION_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_APPLICATION_HPP

#include "aim_detector_module.hpp"
#include "aim_tracker_module.hpp"
#include "buff_detector_module.hpp"
#include "buff_tracker_module.hpp"
#include "camera_switch_module.hpp"
#include "client_module.hpp"
#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/application.hpp"
#include "gimbal_controller_module.hpp"
#include "hik_camera_module.hpp"
#include "omni_decider_module.hpp"
#include "omni_det_module.hpp"
#include "uart_module.hpp"
#include "usb_camera_module.hpp"

namespace full_app
{

/// 装配根：主链 9 个 Module + 全向感知 5 个 Module。
///
/// 主链：HikCamera → CameraSwitch →（AimDetector | BuffDetector | Client）
///       AimDetector → AimTracker ─┐
///       BuffDetector → BuffTracker ┴→ GimbalController（接续）→ GlobalMemory → UART
/// 全向：UsbCamera0/1 → OmniDet0/1 → GlobalMemory → OmniDecider → AimTracker
struct Application : tact::Application<>
{
  FakeClock clock;

  HikCameraModule<Application> hik;
  CameraSwitchModule<Application> camera_switch;
  AimDetectorModule<Application> aim_detector;
  BuffDetectorModule<Application> buff_detector;
  ClientModule<Application> client;
  UartModule<Application> uart;
  AimTrackerModule<Application> aim_tracker;
  BuffTrackerModule<Application> buff_tracker;
  GimbalControllerModule<Application> gimbal;

  UsbCameraModule<Application, Usb0ToDet, 0> usb0;
  UsbCameraModule<Application, Usb1ToDet, 1> usb1;
  OmniDetModule<Application, Usb0ToDet, Omni0Latest, 0> omni_det0;
  OmniDetModule<Application, Usb1ToDet, Omni1Latest, 1> omni_det1;
  OmniDeciderModule<Application> omni_decider;

  Application()
      : hik(*this),
        camera_switch(*this),
        aim_detector(*this),
        buff_detector(*this),
        client(*this),
        uart(*this),
        aim_tracker(*this),
        buff_tracker(*this),
        gimbal(*this),
        usb0(*this),
        usb1(*this),
        omni_det0(*this),
        omni_det1(*this),
        omni_decider(*this)
  {}

  /// 让相机与串口共用同一个假时钟（线程测试用）：相机每帧推进，串口按时钟提前下发 IMU。
  void use_shared_clock()
  {
    hik.attach_clock(clock);
    uart.attach_clock(clock);
  }
};

static_assert(
  tact::check_application<
    HikCameraModule<Application>,
    CameraSwitchModule<Application>,
    AimDetectorModule<Application>,
    BuffDetectorModule<Application>,
    ClientModule<Application>,
    UartModule<Application>,
    AimTrackerModule<Application>,
    BuffTrackerModule<Application>,
    GimbalControllerModule<Application>,
    UsbCameraModule<Application, Usb0ToDet, 0>,
    UsbCameraModule<Application, Usb1ToDet, 1>,
    OmniDetModule<Application, Usb0ToDet, Omni0Latest, 0>,
    OmniDetModule<Application, Usb1ToDet, Omni1Latest, 1>,
    OmniDeciderModule<Application>>(),
  "full_app 端口必须 1-1");

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_APPLICATION_HPP
