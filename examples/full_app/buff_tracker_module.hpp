#ifndef AUTO_AIM_EXAMPLES_FULL_APP_BUFF_TRACKER_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_BUFF_TRACKER_MODULE_HPP

#include <atomic>

#include "bus_util.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/module/module.hpp"
#include "framework/preset/memory/memory.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 能量机关后端跟踪器：符叶观测 → 目标。输入触发，内含状态机（LocalBus）。
/// 小符 / 大符由裁判模式决定，决定使用匀速还是正弦预测。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct BuffTrackerModule : tact::Module<
                             App,
                             tact::InputTrigger,
                             tact::InPort<RuneObs, BuffDetToTrack>,
                             tact::OutPort<BuffTarget, BuffToGimbal>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger,
    tact::InPort<RuneObs, BuffDetToTrack>,
    tact::OutPort<BuffTarget, BuffToGimbal>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;
  using typename Base::LocalAccess;

  tact::GlobalBus<GimbalPose, GimbalFrame> & gimbal;
  tact::GlobalBus<RefereeState, RefereeLatest> & referee;
  tact::LocalBus<BuffFsmState, BuffFsm> & fsm;
  BuffTrackStage<BuffTrackerModule<App>> track;

  std::atomic<int> runs{0};
  std::atomic<int> imu_hits{0};
  std::atomic<int> imu_misses{0};

  explicit BuffTrackerModule(App & app)
      : Base(app),
        gimbal(this->GlobalAccess::template CreateGlobalBus<GimbalPose, GimbalFrame>()),
        referee(this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>()),
        fsm(this->LocalAccess::template CreateLocalBus<BuffFsmState, BuffFsm>()),
        track(*this)
  {}

  void run()
  {
    const RuneObs * obs = this->Port::template get<BuffDetToTrack>();
    if (obs == nullptr) {
      return;
    }
    runs.fetch_add(1);

    const auto pose_handle = gimbal.at(tact::Timestamp{obs->t});
    GimbalPose pose{};
    if (pose_handle.has_value()) {
      pose = *pose_handle->get();
      imu_hits.fetch_add(1);
    } else {
      imu_misses.fetch_add(1);
    }
    const bool big = get_latest(referee).value_or(RefereeState{}).mode == Mode::BigBuff;

    this->Port::template send<BuffToGimbal>(track.process.apply(*obs, pose, pose_handle.has_value(), big));
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_BUFF_TRACKER_MODULE_HPP
