#ifndef TACT_EXAMPLES_DEVICE_APP_APPLICATION_HPP
#define TACT_EXAMPLES_DEVICE_APP_APPLICATION_HPP

#include "module/camera_device.hpp"
#include "module/sink_module.hpp"
#include "module/topics.hpp"
#include "tact/tact.hpp"

namespace device_app
{

/// Device 自持线程出帧，Sink 用 InputTrigger 换到框架线程。
struct Application : tact::Application<>
{
  CameraDevice camera;
  SinkModule sink;

  Application();
};

static_assert(
  tact::check_application<CameraDevice, SinkModule>(), "device_app 端口必须 1-1");

}  // namespace device_app

#endif  // TACT_EXAMPLES_DEVICE_APP_APPLICATION_HPP
