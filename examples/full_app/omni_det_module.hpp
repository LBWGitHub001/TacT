#ifndef AUTO_AIM_EXAMPLES_FULL_APP_OMNI_DET_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_OMNI_DET_MODULE_HPP

#include <atomic>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 全向检测。输入触发，一路相机一个 Module。结果写进自己的「最新值」槽，不走 Port：
/// 多路相机各有自己的 DriveTopic，不把几路 InPort 汇进同一个 Module。
///
/// @tparam App 上层 App 层组件
/// @tparam InTopic 本路相机的 Topic
/// @tparam ResultTopic 本路检测结果的 GlobalBus Topic
/// @tparam Source 相机编号（0 / 1）
template <typename App, typename InTopic, typename ResultTopic, int Source>
struct OmniDetModule : tact::Module<
                         App,
                         tact::InputTrigger<InTopic>,
                         tact::InPort<ImageFrame, InTopic>>
{
  using Base = tact::Module<App, tact::InputTrigger<InTopic>, tact::InPort<ImageFrame, InTopic>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;

  tact::GlobalBus<OmniDetection, ResultTopic> * result = nullptr;
  YoloStage<OmniDetModule<App, InTopic, ResultTopic, Source>> detect;

  std::atomic<int> runs{0};

  explicit OmniDetModule(App & app) : Base(app), detect(*this) {}

  void init() override
  {
    result = &this->GlobalAccess::template CreateGlobalBus<OmniDetection, ResultTopic>();
  }

  void run() override
  {
    const ImageFrame * image = this->Port::template get<InTopic>();
    if (image == nullptr) {
      return;
    }
    runs.fetch_add(1);

    const ArmorList armors = detect.process.apply(*image);
    OmniDetection out{};
    out.frame_id = image->id;
    out.source = Source;
    out.count = armors.count;
    out.valid = armors.count > 0;
    if (out.valid) {
      out.delta_yaw = kSideYaw[Source] + armors.items[0].yaw;
      out.delta_pitch = armors.items[0].pitch;
    }
    put_latest(result, out);
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_OMNI_DET_MODULE_HPP
