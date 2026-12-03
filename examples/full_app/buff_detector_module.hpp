#ifndef AUTO_AIM_EXAMPLES_FULL_APP_BUFF_DETECTOR_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_BUFF_DETECTOR_MODULE_HPP

#include <atomic>

#include "framework/module/module.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 能量机关前端：图像 → 符叶观测。输入触发。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct BuffDetectorModule : refactor::Module<
                              App,
                              refactor::InputTrigger,
                              refactor::InPort<ImageFrame, SwitchToBuff>,
                              refactor::OutPort<RuneObs, BuffDetToTrack>>
{
  using Base = refactor::Module<
    App,
    refactor::InputTrigger,
    refactor::InPort<ImageFrame, SwitchToBuff>,
    refactor::OutPort<RuneObs, BuffDetToTrack>>;

  BuffYoloStage<BuffDetectorModule<App>> detect;
  std::atomic<int> runs{0};

  explicit BuffDetectorModule(App & app) : Base(app), detect(*this) {}

  void run()
  {
    const ImageFrame * image = this->template get<SwitchToBuff>();
    if (image == nullptr) {
      return;
    }
    runs.fetch_add(1);
    this->template send<BuffDetToTrack>(detect.process.apply(*image));
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_BUFF_DETECTOR_MODULE_HPP
