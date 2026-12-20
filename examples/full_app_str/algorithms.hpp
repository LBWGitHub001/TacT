#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_ALGORITHMS_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_ALGORITHMS_HPP

#include <algorithm>
#include <cmath>

#include "module/types.hpp"

namespace full_app_str
{

/// 把角度折到 [-pi, pi]。
inline double limit_rad(double x)
{
  constexpr double kPi = 3.14159265358979323846;
  while (x > kPi) {
    x -= 2 * kPi;
  }
  while (x < -kPi) {
    x += 2 * kPi;
  }
  return x;
}

/// 本文件所有算法都是可替换的假实现：只吃值，不绑 Bus / Memory。

// --- 装甲板检测（自瞄前端、全向检测共用） ----------------------------------

struct IArmorDetector
{
  virtual ~IArmorDetector() = default;
  virtual ArmorList detect(const ImageFrame & image) = 0;
};

/// 按场景描述直接给出装甲板，不跑任何模型。
struct FakeYolo : IArmorDetector
{
  ArmorList detect(const ImageFrame & image) override
  {
    ArmorList out{};
    out.frame_id = image.id;
    out.t = image.t;
    out.count = std::min(image.scene_armors, kMaxArmors);
    for (int i = 0; i < out.count; ++i) {
      out.items[i] = Armor{i + 1, image.scene_yaw + 0.05 * i, image.scene_pitch, 3.0 + i};
    }
    return out;
  }
};

// --- 能量机关检测 ----------------------------------------------------------

struct IRuneDetector
{
  virtual ~IRuneDetector() = default;
  virtual RuneObs detect(const ImageFrame & image) = 0;
};

/// 符叶角度随帧号线性转动。
struct FakeBuffYolo : IRuneDetector
{
  RuneObs detect(const ImageFrame & image) override
  {
    RuneObs out{};
    out.frame_id = image.id;
    out.t = image.t;
    out.visible = image.scene_rune;
    out.angle = 10.0 * image.id;
    return out;
  }
};

// --- 估计（EKF 的替身，自带状态） -------------------------------------------

struct Estimate
{
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
};

struct IAimEstimator
{
  virtual ~IAimEstimator() = default;
  virtual Estimate update(const Armor & armor, const GimbalPose & pose) = 0;
  virtual Estimate predict() const = 0;
  virtual void reset() = 0;
};

/// 世界系 = 云台姿态 + 装甲板相对角，再做一阶平滑。
struct FakeEkf : IAimEstimator
{
  Estimate update(const Armor & armor, const GimbalPose & pose) override
  {
    const Estimate meas{pose.yaw + armor.yaw, pose.pitch + armor.pitch, armor.distance};
    if (!init_) {
      est_ = meas;
      init_ = true;
    } else {
      est_.yaw += 0.5 * (meas.yaw - est_.yaw);
      est_.pitch += 0.5 * (meas.pitch - est_.pitch);
      est_.distance += 0.5 * (meas.distance - est_.distance);
    }
    return est_;
  }

  Estimate predict() const override { return est_; }

  void reset() override
  {
    init_ = false;
    est_ = Estimate{};
  }

 private:
  bool init_ = false;
  Estimate est_{};
};

struct IBuffEstimator
{
  virtual ~IBuffEstimator() = default;
  virtual Estimate update(const RuneObs & obs, const GimbalPose & pose, bool big) = 0;
  virtual Estimate hold() const = 0;
  virtual void reset() = 0;
};

/// 小符匀速、大符正弦。
struct FakeBuffEkf : IBuffEstimator
{
  Estimate update(const RuneObs & obs, const GimbalPose & pose, bool big) override
  {
    constexpr double kDeg = 3.14159265358979323846 / 180.0;
    est_.yaw = big ? pose.yaw + 0.02 * std::sin(obs.angle * kDeg) : pose.yaw + 0.01 * obs.angle;
    est_.pitch = pose.pitch + 0.02;
    est_.distance = 7.0;
    return est_;
  }

  Estimate hold() const override { return est_; }

  void reset() override { est_ = Estimate{}; }

 private:
  Estimate est_{};
};

// --- 全向决策 --------------------------------------------------------------

struct IOmniPolicy
{
  virtual ~IOmniPolicy() = default;
  virtual OmniDecision decide(const OmniDetection & a, const OmniDetection & b) const = 0;
};

/// 装甲板数多者优先，相同取编号小的。
struct FakeDecider : IOmniPolicy
{
  OmniDecision decide(const OmniDetection & a, const OmniDetection & b) const override
  {
    const OmniDetection * best = nullptr;
    for (const OmniDetection * d : {&a, &b}) {
      if (!d->valid) {
        continue;
      }
      if (best == nullptr || d->count > best->count) {
        best = d;
      }
    }
    OmniDecision out{};
    if (best != nullptr) {
      out.valid = true;
      out.source = best->source;
      out.delta_yaw = best->delta_yaw;
      out.delta_pitch = best->delta_pitch;
    }
    return out;
  }
};

// --- 云台规划与开火门限 -----------------------------------------------------

struct IPlanner
{
  virtual ~IPlanner() = default;
  virtual Command plan(const AimTarget & target) = 0;
  virtual Command plan(const BuffTarget & target) = 0;
};

/// 自瞄：Tracking / TempLost 跟随目标；Switching 转向全向目标。大符：Track / TemLose 跟随。
struct FakePlan : IPlanner
{
  Command plan(const AimTarget & t) override
  {
    Command c{};
    c.source = CmdSource::Aim;
    c.frame_id = t.frame_id;
    switch (t.state) {
      case TrackState::Tracking:
      case TrackState::TempLost:
        c.control = true;
        c.yaw = t.yaw;
        c.pitch = t.pitch;
        break;
      case TrackState::Switching:
        c.control = t.omni.valid;
        c.yaw = limit_rad(t.omni.delta_yaw + t.pose_yaw);
        c.pitch = t.omni.delta_pitch;
        break;
      case TrackState::Detecting:
      case TrackState::Lost:
        break;
    }
    return c;
  }

  Command plan(const BuffTarget & t) override
  {
    Command c{};
    c.source = CmdSource::Buff;
    c.frame_id = t.frame_id;
    if (t.state != BuffState::Lose) {
      c.control = true;
      c.yaw = t.yaw;
      c.pitch = t.pitch;
    }
    return c;
  }
};

struct IShootGate
{
  virtual ~IShootGate() = default;
  virtual bool allow(const AimTarget & target) const = 0;
  virtual bool allow(const BuffTarget & target) const = 0;
};

struct FakeShootGate : IShootGate
{
  bool allow(const AimTarget & t) const override
  {
    return t.state == TrackState::Tracking && t.distance < 8.0;
  }

  bool allow(const BuffTarget & t) const override { return t.state == BuffState::Track; }
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_ALGORITHMS_HPP
