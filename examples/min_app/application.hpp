#ifndef REFACTOR_EXAMPLES_MIN_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_MIN_APP_APPLICATION_HPP

#include "aim_module.hpp"
#include "camera_module.hpp"
#include "detector_module.hpp"
#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/application.hpp"
#include "recorder_module.hpp"

namespace min_app
{

/// App 层组件：enable_memory<Global> + enable_bus Global，再组合下一层 Module。
struct Application : tact::Application<>
{
  CameraModule camera;
  DetectorModule detector;
  RecorderModule recorder;
  AimModule aim;

  Application();
};

static_assert(
  tact::check_application<CameraModule, DetectorModule, RecorderModule, AimModule>(),
  "min_app 端口必须 1-1");

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_APPLICATION_HPP
