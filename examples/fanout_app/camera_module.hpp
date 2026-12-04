#ifndef REFACTOR_EXAMPLES_FANOUT_APP_CAMERA_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_CAMERA_MODULE_HPP

#include <atomic>
#include <chrono>

#include "framework/core/memory/bus.hpp"
#include "framework/preset/module/module.hpp"
#include "framework/preset/trigger/timer.hpp"
#include "topics.hpp"

namespace fanout_app
{

struct Application;

/// 周期相机（2ms）。图像走 Port 给检测，同时按帧号放进 GlobalBus 给 Debug 取回原图。
/// `run()` 里不 sleep，节拍由 Timer 给。
struct CameraModule : tact::Module<
                        Application,
                        tact::Timer<2, std::chrono::milliseconds>,
                        tact::OutPort<ImageFrame, CamToDet>>
{
  using Base = tact::Module<
    Application,
    tact::Timer<2, std::chrono::milliseconds>,
    tact::OutPort<ImageFrame, CamToDet>>;

  /// @param parent 装配根
  explicit CameraModule(Application & parent);

  /// 下一帧的帧号，从 0 起。
  std::atomic<int> next_id{0};
  /// 假场景：每帧里装甲板数。
  std::atomic<int> scene_armors{1};
  /// 置 false 暂停出帧（Planner 仍会按周期轮询最新目标）。
  std::atomic<bool> enabled{true};

  void run() override;

 private:
  tact::GlobalBus<ImageFrame, ImageByTime> & images_;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_CAMERA_MODULE_HPP
