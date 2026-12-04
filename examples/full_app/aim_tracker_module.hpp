#ifndef AUTO_AIM_EXAMPLES_FULL_APP_AIM_TRACKER_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_AIM_TRACKER_MODULE_HPP

#include <atomic>
#include <cstdint>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 自瞄后端跟踪器：装甲板 → 规划指令。输入触发，内含状态机（LocalBus）。
///
/// - 云台姿态按装甲板时间戳 at(t)，miss 时用默认姿态继续。
/// - 全向决策取最新值：Lost 且主相机没有装甲板时进入 Switching。
/// - 每拍写一份给客户端看的 TargetInfo。
/// - 模式匹配时经 PlanProcess 写 LatestCommand。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct AimTrackerModule : tact::Module<
                            App,
                            tact::InputTrigger<AimDetToTrack>,
                            tact::InPort<ArmorList, AimDetToTrack>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger<AimDetToTrack>,
    tact::InPort<ArmorList, AimDetToTrack>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;
  using typename Base::LocalAccess;

  tact::GlobalBus<GimbalPose, GimbalFrame> * gimbal = nullptr;
  tact::GlobalBus<OmniDecision, DecidedOmniLatest> * decided = nullptr;
  tact::GlobalBus<TargetInfo, TargetInfoLatest> * target_info = nullptr;
  tact::GlobalBus<RefereeState, RefereeLatest> * referee = nullptr;
  tact::GlobalBus<Command, LatestCommand> * command = nullptr;
  tact::LocalBus<AimFsmState, AimFsm> * fsm = nullptr;
  AimTrackStage<AimTrackerModule<App>> track;
  PlanStage<AimTrackerModule<App>> plan;

  std::atomic<int> runs{0};
  std::atomic<int> imu_hits{0};
  std::atomic<int> imu_misses{0};
  std::atomic<int> aim_cmds{0};
  std::atomic<int> dropped{0};

  explicit AimTrackerModule(App & app) : Base(app), track(*this), plan(*this) {}

  void init() override
  {
    gimbal = &this->GlobalAccess::template CreateGlobalBus<GimbalPose, GimbalFrame>();
    decided = &this->GlobalAccess::template CreateGlobalBus<OmniDecision, DecidedOmniLatest>();
    target_info = &this->GlobalAccess::template CreateGlobalBus<TargetInfo, TargetInfoLatest>();
    referee = &this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>();
    command = &this->GlobalAccess::template CreateGlobalBus<Command, LatestCommand>();
    fsm = &this->LocalAccess::template CreateLocalBus<AimFsmState, AimFsm>();
  }

  void run() override
  {
    const ArmorList * armors = this->Port::template get<AimDetToTrack>();
    if (armors == nullptr) {
      return;
    }
    runs.fetch_add(1);

    const auto pose_handle = gimbal->at(tact::Timestamp{armors->t});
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

    const Mode mode = get_latest(referee).value_or(RefereeState{}).mode;
    if (mode == Mode::AutoAim) {
      Command c = plan.process.apply(out);
      c.seq = ++seq_;
      put_latest(command, c);
      aim_cmds.fetch_add(1);
    } else {
      dropped.fetch_add(1);
    }
  }

 private:
  std::uint64_t seq_ = 0;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_AIM_TRACKER_MODULE_HPP
