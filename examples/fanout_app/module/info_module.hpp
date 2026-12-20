#ifndef REFACTOR_EXAMPLES_FANOUT_APP_INFO_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_INFO_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "types.hpp"

namespace fanout_app
{

struct Application;

/// 目标信息发布（对应 `ros2.publish(target_info)`）：每帧一次，记录最后一份。按帧号去重。
struct InfoPublisherModule : tact::Module<
                               Application,
                               tact::InputTrigger<tact::Topic<"TrackToInfo">>,
                               tact::InPort<TargetFrame, tact::Topic<"TrackToInfo">>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<tact::Topic<"TrackToInfo">>, tact::InPort<TargetFrame, tact::Topic<"TrackToInfo">>>;

  /// @param parent 装配根
  explicit InfoPublisherModule(Application & parent);

  std::atomic<int> published{0};
  std::atomic<int> last_frame{-1};
  std::atomic<bool> last_valid{false};
  FrameLog frame_ids;

  void run() override;

 private:
  int last_id_ = -1;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_INFO_MODULE_HPP
