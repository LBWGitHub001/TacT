#ifndef AUTO_AIM_EXAMPLES_FULL_APP_BUFF_DETECTOR_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_BUFF_DETECTOR_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "stages.hpp"
#include "types.hpp"

namespace full_app
{

/// 能量机关前端：图像 → 符叶观测。输入触发。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct BuffDetectorModule : tact::Module<App, tact::Listen<"BuffImage">,
                                         tact::InPort<ImageFrame, "BuffImage">,
                                         tact::OutPort<RuneObs, "BuffObservations">>
{
  using Base = tact::Module<App, tact::Listen<"BuffImage">,
                            tact::InPort<ImageFrame, "BuffImage">,
                            tact::OutPort<RuneObs, "BuffObservations">>;
  using typename Base::Port;

  BuffYoloStage<BuffDetectorModule<App>> detect;
  std::atomic<int> runs{0};

  explicit BuffDetectorModule(App & app) : Base(app), detect(*this) {}

  void run()
  {
    const ImageFrame * image = this->template get<"BuffImage">();
    if (image == nullptr) {
      return;
    }
    runs.fetch_add(1);
    this->template send<"BuffObservations">(detect.process.apply(*image));
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_BUFF_DETECTOR_MODULE_HPP
