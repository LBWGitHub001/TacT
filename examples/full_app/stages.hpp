#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STAGES_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STAGES_HPP

#include "algorithms.hpp"
#include "framework/data/data_handle.hpp"
#include "framework/module/module.hpp"
#include "topics.hpp"

namespace full_app
{

// Stage 无 Port、无 Trigger。Process 拿 LocalBus / 算法引用，算法不绑 Bus。

// --- 检测：装甲板 ----------------------------------------------------------

struct DetectProcess
{
  IArmorDetector & algo;
  ArmorList apply(const ImageFrame & image) { return algo.detect(image); }
};

/// 自瞄前端与全向检测共用。
template <typename Parent>
struct YoloStage : ckyf::Stage<Parent>
{
  FakeYolo algo;
  DetectProcess process;

  explicit YoloStage(Parent & m) : ckyf::Stage<Parent>(m), process{algo} {}
};

// --- 检测：能量机关 --------------------------------------------------------

struct BuffDetectProcess
{
  IRuneDetector & algo;
  RuneObs apply(const ImageFrame & image) { return algo.detect(image); }
};

template <typename Parent>
struct BuffYoloStage : ckyf::Stage<Parent>
{
  FakeBuffYolo algo;
  BuffDetectProcess process;

  explicit BuffYoloStage(Parent & m) : ckyf::Stage<Parent>(m), process{algo} {}
};

// --- 自瞄 Tracker：状态机 + EKF --------------------------------------------

/// 状态机在 LocalBus，Process 每拍取出、推进、写回；算法只做数值估计。
struct AimTrackProcess
{
  ckyf::LocalBus<AimFsmState, AimFsm> & fsm;
  IAimEstimator & estimator;

  static AimFsmState step(AimFsmState s, bool has_armor, bool omni_valid)
  {
    switch (s.state) {
      case TrackState::Lost:
        if (has_armor) {
          s.state = TrackState::Detecting;
          s.detect_count = 1;
          s.lost_count = 0;
        } else if (omni_valid) {
          s.state = TrackState::Switching;
        }
        break;
      case TrackState::Detecting:
        if (has_armor) {
          if (++s.detect_count >= kDetectConfirm) {
            s.state = TrackState::Tracking;
          }
        } else {
          s = AimFsmState{};
        }
        break;
      case TrackState::Tracking:
        if (!has_armor) {
          s.state = TrackState::TempLost;
          s.lost_count = 1;
        }
        break;
      case TrackState::TempLost:
        if (has_armor) {
          s.state = TrackState::Tracking;
          s.lost_count = 0;
        } else if (++s.lost_count >= kTempLostMax) {
          s = AimFsmState{};
        }
        break;
      case TrackState::Switching:
        if (has_armor) {
          s.state = TrackState::Detecting;
          s.detect_count = 1;
        } else if (!omni_valid) {
          s = AimFsmState{};
        }
        break;
    }
    return s;
  }

  AimTarget apply(
    const ArmorList & armors, const GimbalPose & pose, bool imu_hit, const OmniDecision & omni)
  {
    const AimFsmState * cur = fsm.get();
    const AimFsmState prev = cur == nullptr ? AimFsmState{} : *cur;
    const AimFsmState next = step(prev, armors.count > 0, omni.valid);

    Estimate est = armors.count > 0 ? estimator.update(armors.items[0], pose) : estimator.predict();
    if (next.state == TrackState::Lost) {
      estimator.reset();
      est = Estimate{};
    }

    AimTarget out{};
    out.frame_id = armors.frame_id;
    out.t = armors.t;
    out.state = next.state;
    out.imu_hit = imu_hit;
    out.pose_yaw = pose.yaw;
    out.yaw = est.yaw;
    out.pitch = est.pitch;
    out.distance = est.distance;
    out.omni = omni;

    fsm.put(ckyf::DataHandle<AimFsmState>(next));
    return out;
  }
};

template <typename Parent>
struct AimTrackStage : ckyf::Stage<Parent>
{
  using Base = ckyf::Stage<Parent>;
  using typename Base::LocalAccess;

  FakeEkf algo;
  AimTrackProcess process;

  explicit AimTrackStage(Parent & m)
      : Base(m),
        process{this->LocalAccess::template CreateLocalBus<AimFsmState, AimFsm>(), algo}
  {}
};

// --- 大符 Tracker ----------------------------------------------------------

struct BuffTrackProcess
{
  ckyf::LocalBus<BuffFsmState, BuffFsm> & fsm;
  IBuffEstimator & estimator;

  static BuffFsmState step(BuffFsmState s, bool visible)
  {
    switch (s.state) {
      case BuffState::Lose:
        if (visible) {
          s.state = BuffState::Track;
          s.lost_count = 0;
        }
        break;
      case BuffState::Track:
        if (!visible) {
          s.state = BuffState::TemLose;
          s.lost_count = 1;
        }
        break;
      case BuffState::TemLose:
        if (visible) {
          s.state = BuffState::Track;
          s.lost_count = 0;
        } else if (++s.lost_count >= kBuffTempLostMax) {
          s = BuffFsmState{};
        }
        break;
    }
    return s;
  }

  BuffTarget apply(const RuneObs & obs, const GimbalPose & pose, bool imu_hit, bool big)
  {
    const BuffFsmState * cur = fsm.get();
    const BuffFsmState prev = cur == nullptr ? BuffFsmState{} : *cur;
    const BuffFsmState next = step(prev, obs.visible);

    Estimate est = obs.visible ? estimator.update(obs, pose, big) : estimator.hold();
    if (next.state == BuffState::Lose) {
      estimator.reset();
      est = Estimate{};
    }

    BuffTarget out{};
    out.frame_id = obs.frame_id;
    out.t = obs.t;
    out.state = next.state;
    out.imu_hit = imu_hit;
    out.big = big;
    out.yaw = est.yaw;
    out.pitch = est.pitch;

    fsm.put(ckyf::DataHandle<BuffFsmState>(next));
    return out;
  }
};

template <typename Parent>
struct BuffTrackStage : ckyf::Stage<Parent>
{
  using Base = ckyf::Stage<Parent>;
  using typename Base::LocalAccess;

  FakeBuffEkf algo;
  BuffTrackProcess process;

  explicit BuffTrackStage(Parent & m)
      : Base(m),
        process{this->LocalAccess::template CreateLocalBus<BuffFsmState, BuffFsm>(), algo}
  {}
};

// --- 云台规划 + 开火门限 -----------------------------------------------------

struct PlanProcess
{
  IPlanner & planner;
  IShootGate & gate;

  Command apply(const AimTarget & t)
  {
    Command c = planner.plan(t);
    c.shoot = c.control && gate.allow(t);
    return c;
  }

  Command apply(const BuffTarget & t)
  {
    Command c = planner.plan(t);
    c.shoot = c.control && gate.allow(t);
    return c;
  }
};

template <typename Parent>
struct PlanStage : ckyf::Stage<Parent>
{
  FakePlan planner;
  FakeShootGate gate;
  PlanProcess process;

  explicit PlanStage(Parent & m) : ckyf::Stage<Parent>(m), process{planner, gate} {}
};

// --- 全向决策 --------------------------------------------------------------

struct DecideProcess
{
  IOmniPolicy & policy;
  OmniDecision apply(const OmniDetection & a, const OmniDetection & b)
  {
    return policy.decide(a, b);
  }
};

template <typename Parent>
struct DecideStage : ckyf::Stage<Parent>
{
  FakeDecider algo;
  DecideProcess process;

  explicit DecideStage(Parent & m) : ckyf::Stage<Parent>(m), process{algo} {}
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STAGES_HPP
