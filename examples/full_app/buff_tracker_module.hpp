#ifndef AUTO_AIM_EXAMPLES_FULL_APP_BUFF_TRACKER_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_BUFF_TRACKER_MODULE_HPP

#include <atomic>
#include <cstdint>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 能量机关后端跟踪器：符叶观测 → 规划指令。输入触发，内含状态机（LocalBus）。
/// 小符 / 大符由裁判模式决定，决定使用匀速还是正弦预测。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct BuffTrackerModule : tact::Module<
                             App,
                             tact::InputTrigger<BuffDetToTrack>,
                             tact::InPort<RuneObs, BuffDetToTrack>>
{
  using Base = tact::Module<
    App,
    tact::InputTrigger<BuffDetToTrack>,
    tact::InPort<RuneObs, BuffDetToTrack>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;
  using typename Base::LocalAccess;

  tact::GlobalBus<GimbalPose, GimbalFrame> * gimbal = nullptr;
  tact::GlobalBus<RefereeState, RefereeLatest> * referee = nullptr;
  tact::GlobalBus<Command, LatestCommand> * command = nullptr;
  tact::LocalBus<BuffFsmState, BuffFsm> * fsm = nullptr;
  BuffTrackStage<BuffTrackerModule<App>> track;
  PlanStage<BuffTrackerModule<App>> plan;

  std::atomic<int> runs{0};
  std::atomic<int> imu_hits{0};
  std::atomic<int> imu_misses{0};
  std::atomic<int> buff_cmds{0};
  std::atomic<int> dropped{0};

  explicit BuffTrackerModule(App & app) : Base(app), track(*this), plan(*this) {}

  void init() override
  {
    gimbal = &this->GlobalAccess::template CreateGlobalBus<GimbalPose, GimbalFrame>();
    referee = &this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>();
    command = &this->GlobalAccess::template CreateGlobalBus<Command, LatestCommand>();
    fsm = &this->LocalAccess::template CreateLocalBus<BuffFsmState, BuffFsm>();
  }

  void run() override
  {
    const RuneObs * obs = this->Port::template get<BuffDetToTrack>();
    if (obs == nullptr) {
      return;
    }
    runs.fetch_add(1);

    const auto pose_handle = gimbal->at(tact::Timestamp{obs->t});
    GimbalPose pose{};
    if (pose_handle.has_value()) {
      pose = *pose_handle->get();
      imu_hits.fetch_add(1);
    } else {
      imu_misses.fetch_add(1);
    }
    const Mode mode = get_latest(referee).value_or(RefereeState{}).mode;
    const bool big = mode == Mode::BigBuff;

    const BuffTarget out = track.process.apply(*obs, pose, pose_handle.has_value(), big);

    if (mode == Mode::SmallBuff || mode == Mode::BigBuff) {
      Command c = plan.process.apply(out);
      c.seq = ++seq_;
      put_latest(command, c);
      buff_cmds.fetch_add(1);
    } else {
      dropped.fetch_add(1);
    }
  }

 private:
  std::uint64_t seq_ = 0;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_BUFF_TRACKER_MODULE_HPP
