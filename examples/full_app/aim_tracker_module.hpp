#ifndef AUTO_AIM_EXAMPLES_FULL_APP_AIM_TRACKER_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_AIM_TRACKER_MODULE_HPP

#include <atomic>

#include "bus_util.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/module/module.hpp"
#include "framework/preset/memory/memory.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 自瞄后端跟踪器：装甲板 → 目标。输入触发，内含状态机（LocalBus）。
///
/// - 云台姿态按装甲板时间戳 at(t)，miss 时用默认姿态继续。
/// - 全向决策取最新值：Lost 且主相机没有装甲板时进入 Switching。
/// - 每拍写一份给客户端看的 TargetInfo。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct AimTrackerModule : tact::Module<
                            App,
                            tact::InputTrigger,
                            tact::InPort<ArmorList, AimDetToTrack>,
                            tact::OutPort<AimTarget, AimToGimbal>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger,
    tact::InPort<ArmorList, AimDetToTrack>,
    tact::OutPort<AimTarget, AimToGimbal>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;
  using typename Base::LocalAccess;

  tact::GlobalBus<GimbalPose, GimbalFrame> & gimbal;
  tact::GlobalBus<OmniDecision, DecidedOmniLatest> & decided;
  tact::GlobalBus<TargetInfo, TargetInfoLatest> & target_info;
  tact::LocalBus<AimFsmState, AimFsm> & fsm;
  AimTrackStage<AimTrackerModule<App>> track;

  std::atomic<int> runs{0};
  std::atomic<int> imu_hits{0};
  std::atomic<int> imu_misses{0};

  explicit AimTrackerModule(App & app)
      : Base(app),
        gimbal(this->GlobalAccess::template CreateGlobalBus<GimbalPose, GimbalFrame>()),
        decided(this->GlobalAccess::template CreateGlobalBus<OmniDecision, DecidedOmniLatest>()),
        target_info(this->GlobalAccess::template CreateGlobalBus<TargetInfo, TargetInfoLatest>()),
        fsm(this->LocalAccess::template CreateLocalBus<AimFsmState, AimFsm>()),
        track(*this)
  {}

  void run()
  {
    const ArmorList * armors = this->Port::template get<AimDetToTrack>();
    if (armors == nullptr) {
      return;
    }
    runs.fetch_add(1);

    const auto pose_handle = gimbal.at(tact::Timestamp{armors->t});
    GimbalPose pose{};
    if (pose_handle.has_value()) {
      pose = *pose_handle->get();
      imu_hits.fetch_add(1);
    } else {
      imu_misses.fetch_add(1);
    }
    const OmniDecision omni = get_latest(decided).value_or(OmniDecision{});

    const AimTarget out = track.process.apply(*armors, pose, pose_handle.has_value(), omni);

    TargetInfo info{};
    info.valid = out.state == TrackState::Tracking || out.state == TrackState::TempLost;
    info.frame_id = out.frame_id;
    info.yaw = out.yaw;
    info.pitch = out.pitch;
    info.distance = out.distance;
    put_latest(target_info, info);

    this->Port::template send<AimToGimbal>(out);
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_AIM_TRACKER_MODULE_HPP
