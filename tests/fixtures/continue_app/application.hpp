#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_APPLICATION_HPP

#include "module/camera_module.hpp"
#include "module/detector_module.hpp"
#include "module/uart_sink_module.hpp"
#include "tact/tact.hpp"

namespace continue_app
{

/// 同线程过程示例：Camera → Detector（内含 Solver / Aimer Process）→ UartSink。
///
/// Detector 的框架线程上 `detect → solver → aimer` 再 `send`，中间不走 Port。
struct Application : tact::Application<>
{
  CameraModule camera;
  DetectorModule detector;
  UartSinkModule sink;

  Application();
};

static_assert(
  tact::check_application<CameraModule, DetectorModule, UartSinkModule>(),
  "continue_app 端口必须 1-1");

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_APPLICATION_HPP
