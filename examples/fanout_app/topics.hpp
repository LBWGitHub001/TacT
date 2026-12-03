#ifndef REFACTOR_EXAMPLES_FANOUT_APP_TOPICS_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_TOPICS_HPP

#include <atomic>
#include <mutex>
#include <vector>

namespace fanout_app
{

// --- Port Topic（1-1，谁连谁）---------------------------------------------

struct CamToDet {};
struct DetToTrack {};
/// Tracker 的三路出口：同一 Type（TargetFrame），三个 Topic，三次显式 send。
struct TrackToPlan {};
struct TrackToInfo {};
struct TrackToDebug {};
struct PlanToUart {};

// --- Bus Topic -------------------------------------------------------------

/// GlobalBus：相机按帧时间戳放原图，Debug 之后 at(t) 取回。
struct ImageByTime {};
/// LocalBus：Tracker 状态机。
struct TrackFsm {};

// --- 载荷 --------------------------------------------------------------------

/// 假图像。scene_armors 描述这帧里有几块装甲板，检测不跑任何模型。
struct ImageFrame
{
  int id = 0;
  int scene_armors = 0;
};

struct Detection
{
  int frame_id = -1;
  int count = 0;
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
};

/// 对齐 sentry 的 tracker 状态。
enum class TrackState : int { Lost = 0, Detecting, Tracking, TempLost };

struct TrackFsmState
{
  TrackState state = TrackState::Lost;
  int detect_count = 0;
  int lost_count = 0;
};

/// Tracker 的输出：规划、目标信息、debug 三路各拿同一份。
struct TargetFrame
{
  int frame_id = -1;
  TrackState state = TrackState::Lost;
  bool valid = false;
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
};

struct Command
{
  int frame_id = -1;
  bool control = false;
  double yaw = 0;
  double pitch = 0;
  long seq = 0;
};

/// Detecting 连续见到装甲板达到该次数进入 Tracking。
inline constexpr int kDetectConfirm = 3;
/// TempLost 连续丢失达到该次数回到 Lost。
inline constexpr int kTempLostMax = 5;
/// 一帧里最多装甲板数。
inline constexpr int kMaxArmors = 4;

inline const char * to_string(TrackState s)
{
  switch (s) {
    case TrackState::Lost: return "lost";
    case TrackState::Detecting: return "detecting";
    case TrackState::Tracking: return "tracking";
    case TrackState::TempLost: return "temp_lost";
  }
  return "?";
}

/// 线程安全的帧号流水，测试用来比对三路分支看到的帧序列。
class FrameLog
{
 public:
  void push(int id)
  {
    std::lock_guard<std::mutex> lock(mu_);
    ids_.push_back(id);
  }

  std::vector<int> snapshot() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return ids_;
  }

 private:
  mutable std::mutex mu_;
  std::vector<int> ids_;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_TOPICS_HPP
