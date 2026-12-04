#ifndef AUTO_AIM_EXAMPLES_FULL_APP_USB_CAMERA_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_USB_CAMERA_MODULE_HPP

#include <atomic>

#include "framework/preset/module/module.hpp"
#include "topics.hpp"

namespace full_app
{

/// 侧视 USB 相机。自触发，一路一个 Module、一个 Topic。
///
/// @tparam App 上层 App 层组件
/// @tparam OutTopic 本路输出 Topic
/// @tparam Source 相机编号（0 / 1）
template <typename App, typename OutTopic, int Source>
struct UsbCameraModule : tact::Module<
                           App,
                           tact::SelfTrigger,
                           tact::OutPort<ImageFrame, OutTopic>>
{
  using Base = tact::Module<App, tact::SelfTrigger, tact::OutPort<ImageFrame, OutTopic>>;
  using Base::Base;
  using typename Base::Port;

  std::atomic<int> next_id{0};
  std::atomic<int> scene_armors{0};

  void run()
  {
    ImageFrame frame{};
    frame.id = next_id.fetch_add(1);
    frame.t = frame.id;
    frame.source = Source;
    frame.scene_armors = scene_armors.load();
    this->Port::template send<OutTopic>(frame);
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_USB_CAMERA_MODULE_HPP
