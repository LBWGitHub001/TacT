#ifndef REFACTOR_EXAMPLES_MIN_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_MIN_APP_APPLICATION_HPP

#include "aim_module.hpp"
#include "camera_module.hpp"
#include "detector_module.hpp"
#include "framework/check/check_application.hpp"
#include "framework/plugin/plugin.hpp"
#include "recorder_module.hpp"

namespace min_app
{

/// App 层组件：enable_memory<Global> + enable_bus Global，再组合下一层 Module。
struct Application : refactor::Application<>
{
  CameraModule<Application> camera;
  DetectorModule<Application> detector;
  RecorderModule<Application> recorder;
  AimModule<Application> aim;

  Application() : camera(*this), detector(*this), recorder(*this), aim(*this) {}
};

static_assert(
  refactor::check_application<
    CameraModule<Application>,
    DetectorModule<Application>,
    RecorderModule<Application>,
    AimModule<Application>>(),
  "min_app 端口必须 1-1");

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_APPLICATION_HPP
