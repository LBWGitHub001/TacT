#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_CAMERA_MODULE_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_CAMERA_MODULE_HPP

#include <atomic>
#include <chrono>

#include "tact/tact.hpp"
#include "types.hpp"

namespace continue_app
{

struct Application;

/// 周期相机（2ms）。每帧先把云台姿态按帧号写进 GlobalBus，再 send 图像，
/// 保证下游 `at(帧号)` 一定能对上。`run()` 里不 sleep，节拍由 Timer 给。
struct CameraModule : tact::Module<
                        Application,
                        tact::Timer<2, std::chrono::milliseconds>,
                        tact::OutPort<Frame, tact::Topic<"CamToDet">>>
{
  using Base = tact::Module<
    Application,
    tact::Timer<2, std::chrono::milliseconds>,
    tact::OutPort<Frame, tact::Topic<"CamToDet">>>;

  /// @param parent 装配根
  explicit CameraModule(Application & parent);

  void init() override;

  /// 下一帧的帧号，从 0 起。
  std::atomic<int> next_id{0};
  /// 假场景：这一帧里有没有装甲板。
  std::atomic<bool> armor_visible{true};
  /// 置 false 暂停出帧。
  std::atomic<bool> enabled{true};

  void run() override;

 private:
  tact::GlobalBus<Pose, tact::Topic<"PoseByTime">> * pose_ = nullptr;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_CAMERA_MODULE_HPP
