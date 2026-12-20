#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_BUFF_DETECTOR_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_BUFF_DETECTOR_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "stages.hpp"
#include "types.hpp"

namespace full_app_str
{

/// 能量机关前端：图像 → 符叶观测。输入触发。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct BuffDetectorModule : tact::Module<
                              App,
                              tact::InputTrigger<tact::Topic<"SwitchToBuff">>,
                              tact::InPort<ImageFrame, tact::Topic<"SwitchToBuff">>,
                              tact::OutPort<RuneObs, tact::Topic<"BuffDetToTrack">>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger<tact::Topic<"SwitchToBuff">>,
    tact::InPort<ImageFrame, tact::Topic<"SwitchToBuff">>,
    tact::OutPort<RuneObs, tact::Topic<"BuffDetToTrack">>>;
  using typename Base::Port;

  BuffYoloStage<BuffDetectorModule<App>> detect;
  std::atomic<int> runs{0};

  explicit BuffDetectorModule(App & app) : Base(app), detect(*this) {}

  void run()
  {
    const ImageFrame * image = this->Port::template get<tact::Topic<"SwitchToBuff">>();
    if (image == nullptr) {
      return;
    }
    runs.fetch_add(1);
    this->Port::template send<tact::Topic<"BuffDetToTrack">>(detect.process.apply(*image));
  }
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_BUFF_DETECTOR_MODULE_HPP
