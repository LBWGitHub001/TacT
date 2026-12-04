#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_APPLICATION_HPP

#include <atomic>

#include "aimer_module.hpp"
#include "camera_module.hpp"
#include "detector_module.hpp"
#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/application.hpp"
#include "solver_module.hpp"
#include "uart_sink_module.hpp"

namespace continue_app
{

/// 接续触发器示例，原型是 auto_aim_ 的 standard.cpp 主循环：
/// detect → solve → aim → send 在同一圈里，中间没有线程切换。
///
///   Camera(Timer) → Detector(Input) ⇒ Solver(Continuation) ⇒ Aimer(Continuation) → UartSink(Input)
///
/// `⇒` 是同线程接续：检测线程 `detector.run()` 返回后紧接着 `solver.run()`、`aimer.run()`。
/// 成员按这条链的顺序声明，`spin_once()` 按这个顺序跑一拍。
struct Application : tact::Application<>
{
  /// ChainLoop 每圈开始时 +1、结束时 -1。接续 Module 据此证明自己嵌在检测线程那一圈里。
  std::atomic<int> chain_in_flight{0};

  CameraModule camera;
  DetectorModule detector;
  SolverModule solver;
  AimerModule aimer;
  UartSinkModule sink;

  Application();
};

static_assert(
  tact::check_application<CameraModule, DetectorModule, SolverModule, AimerModule, UartSinkModule>(),
  "continue_app 端口必须 1-1");

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_APPLICATION_HPP
