#ifndef AUTO_AIM_EXAMPLES_FULL_APP_AIM_DETECTOR_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_AIM_DETECTOR_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "stages.hpp"
#include "types.hpp"

namespace full_app
{

/// 自瞄前端：图像 → 装甲板列表。输入触发。即使没有装甲板也发空列表，让后端状态机推进。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct AimDetectorModule : tact::Module<App, tact::InputTrigger<tact::Topic<"AimImage">>,
                                        tact::InPort<ImageFrame, tact::Topic<"AimImage">>,
                                        tact::OutPort<ArmorList, tact::Topic<"ArmorObservations">>>
{
  using Base = tact::Module<App, tact::InputTrigger<tact::Topic<"AimImage">>,
                            tact::InPort<ImageFrame, tact::Topic<"AimImage">>,
                            tact::OutPort<ArmorList, tact::Topic<"ArmorObservations">>>;
  using typename Base::Port;

  YoloStage<AimDetectorModule<App>> detect;
  std::atomic<int> runs{0};

  explicit AimDetectorModule(App & app) : Base(app), detect(*this) {}

  void run()
  {
    const ImageFrame * image = this->Port::template get<tact::Topic<"AimImage">>();
    if (image == nullptr) {
      return;
    }
    runs.fetch_add(1);
    this->Port::template send<tact::Topic<"ArmorObservations">>(detect.process.apply(*image));
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_AIM_DETECTOR_MODULE_HPP
