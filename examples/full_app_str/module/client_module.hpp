#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_CLIENT_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_CLIENT_MODULE_HPP

#include <atomic>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "types.hpp"

namespace full_app_str
{

/// 自定义客户端。输入触发，只在 Router 把图像分给它（Idle）时跑。
/// 每次读最新目标信息，发布给客户端；同一帧的目标信息只发布一次。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct ClientModule : tact::Module<
                        App,
                        tact::InputTrigger<tact::Topic<"SwitchToClient">>,
                        tact::InPort<ImageFrame, tact::Topic<"SwitchToClient">>>
{
  using Base =
    tact::Module<App, tact::InputTrigger<tact::Topic<"SwitchToClient">>, tact::InPort<ImageFrame, tact::Topic<"SwitchToClient">>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;

  tact::GlobalBus<TargetInfo, tact::Topic<"TargetInfoLatest">> * target_info = nullptr;

  std::atomic<int> frames{0};
  std::atomic<int> last_frame_id{-1};
  std::atomic<int> published{0};
  std::atomic<int> last_info_frame{-1};

  explicit ClientModule(App & app) : Base(app) {}

  void init() override
  {
    CREATE_GLOBAL_BUS(target_info);
  }

  void run() override
  {
    const ImageFrame * image = this->Port::template get<tact::Topic<"SwitchToClient">>();
    if (image == nullptr) {
      return;
    }
    frames.fetch_add(1);
    last_frame_id.store(image->id);

    const auto info = get_latest(target_info);
    if (info.has_value() && info->valid && info->frame_id != last_info_frame.load()) {
      last_info_frame.store(info->frame_id);
      published.fetch_add(1);
    }
  }
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_CLIENT_MODULE_HPP
