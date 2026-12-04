#ifndef AUTO_AIM_EXAMPLES_FULL_APP_HIK_CAMERA_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_HIK_CAMERA_MODULE_HPP

#include <atomic>

#include "framework/preset/module/module.hpp"
#include "topics.hpp"

namespace full_app
{

/// 主相机。自触发，只有一个 OutPort；分流由下游 CameraSwitch 决定。
///
/// 没有挂时钟时，帧时间戳 = 帧号。挂了 FakeClock 则每帧推进时钟。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct HikCameraModule : tact::Module<
                           App,
                           tact::SelfTrigger,
                           tact::OutPort<ImageFrame, HikToSwitch>>
{
  using Base =
    tact::Module<App, tact::SelfTrigger, tact::OutPort<ImageFrame, HikToSwitch>>;
  using Base::Base;
  using typename Base::Port;

  std::atomic<int> next_id{0};
  std::atomic<int> scene_armors{0};
  std::atomic<bool> scene_rune{false};
  std::atomic<double> scene_yaw{0.2};
  std::atomic<double> scene_pitch{0.1};

  /// 挂上假时钟后，帧时间戳取时钟。须在线程启动前调用。
  void attach_clock(FakeClock & clock) { clock_ = &clock; }

  void run()
  {
    ImageFrame frame{};
    frame.id = next_id.fetch_add(1);
    frame.t = clock_ != nullptr ? clock_->now.fetch_add(1) + 1 : frame.id;
    frame.source = -1;
    frame.scene_armors = scene_armors.load();
    frame.scene_rune = scene_rune.load();
    frame.scene_yaw = scene_yaw.load();
    frame.scene_pitch = scene_pitch.load();
    this->Port::template send<HikToSwitch>(frame);
  }

 private:
  FakeClock * clock_ = nullptr;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_HIK_CAMERA_MODULE_HPP
