#ifndef REFACTOR_EXAMPLES_FANOUT_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_APPLICATION_HPP

#include "camera_module.hpp"
#include "debug_module.hpp"
#include "detector_module.hpp"
#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/application.hpp"
#include "info_module.hpp"
#include "planner_module.hpp"
#include "tracker_module.hpp"
#include "uart_sink_module.hpp"

namespace fanout_app
{

/// 扇出示例，原型是 auto_aim_ 的 sentry_debug.cpp：
///
///   Camera → Detector → Tracker ─┬→ Planner → UartSink   （指令）
///                                ├→ InfoPublisher         （ROS2 目标信息）
///                                └→ DebugPlot             （debug 绘图，慢）
///
/// 成员按拓扑序声明，`spin_once()` 按这个顺序跑一拍。
struct Application : tact::Application<>
{
  CameraModule camera;
  DetectorModule detector;
  TrackerModule tracker;
  PlannerModule planner;
  UartSinkModule sink;
  InfoPublisherModule info;
  DebugPlotModule debug;

  Application();
};

static_assert(
  tact::check_application<
    CameraModule,
    DetectorModule,
    TrackerModule,
    PlannerModule,
    UartSinkModule,
    InfoPublisherModule,
    DebugPlotModule>(),
  "fanout_app 端口必须 1-1");

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_APPLICATION_HPP
