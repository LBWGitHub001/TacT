#ifndef AUTO_AIM_EXAMPLES_FULL_APP_TOPICS_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_TOPICS_HPP

#include <array>
#include <atomic>
#include <cstdint>

namespace full_app
{

// ---------------------------------------------------------------------------
// Port Topic（直连 1-1，谁连谁）
// ---------------------------------------------------------------------------

struct HikToSwitch {};
struct SwitchToAim {};
struct SwitchToBuff {};
struct SwitchToClient {};
struct AimDetToTrack {};
struct BuffDetToTrack {};
struct AimToGimbal {};
struct BuffToGimbal {};
struct Usb0ToDet {};
struct Usb1ToDet {};

// ---------------------------------------------------------------------------
// GlobalBus Topic（跨 Module 存储）
// ---------------------------------------------------------------------------

/// 带时间戳：云台姿态，UART 写，各 Tracker at(t)。
struct GimbalFrame {};
/// 带时间戳：底盘状态，UART 写。
struct ChassisFrame {};
/// 最新值：裁判 / 操作手模式，UART 写，CameraSwitch / BuffTracker / GimbalController 读。
struct RefereeLatest {};
/// 最新值：云台指令，GimbalController 写，UART 读后发出。
struct LatestCommand {};
/// 最新值：给自定义客户端看的目标信息，AimTracker 写，Client 读。
struct TargetInfoLatest {};
/// 最新值：两路全向检测结果，各自一个 Topic（同一 Topic 不能多写者）。
struct Omni0Latest {};
struct Omni1Latest {};
/// 最新值：OmniDecider 的决策，AimTracker 读。
struct DecidedOmniLatest {};

// ---------------------------------------------------------------------------
// LocalBus Topic（模块内状态机）
// ---------------------------------------------------------------------------

struct AimFsm {};
struct BuffFsm {};

// ---------------------------------------------------------------------------
// 常量
// ---------------------------------------------------------------------------

inline constexpr int kMaxArmors = 4;
/// Detecting 连续见到装甲板达到该次数进入 Tracking。
inline constexpr int kDetectConfirm = 3;
/// TempLost 连续丢失达到该次数回到 Lost。
inline constexpr int kTempLostMax = 5;
/// 大符 TemLose 连续丢失达到该次数回到 Lose。
inline constexpr int kBuffTempLostMax = 3;
/// 侧视相机相对车体的偏航（rad）：0 号偏左，1 号偏右。
inline constexpr double kSideYaw[2] = {0.8, -0.8};

// ---------------------------------------------------------------------------
// 载荷
// ---------------------------------------------------------------------------

/// 下位机经裁判 / 操作手选择的模式。对齐 io::GimbalMode。
enum class Mode : int { Idle = 0, AutoAim = 1, SmallBuff = 2, BigBuff = 3 };

/// CameraSwitch 的出口。
enum class Route : int { None = 0, Aim, Buff, Client };

/// 自瞄 Tracker 状态机。
enum class TrackState : int { Lost = 0, Detecting, Tracking, TempLost, Switching };

/// 大符 Tracker 状态机。对齐 Track_status。
enum class BuffState : int { Lose = 0, TemLose, Track };

/// 指令来源。
enum class CmdSource : int { None = 0, Aim, Buff };

/// 假图像。像素用 scene_* 代替，检测算法按场景描述出结果。
struct ImageFrame
{
  int id = 0;
  std::int64_t t = 0;
  int source = -1;  // -1 主相机，0/1 侧视 USB
  int scene_armors = 0;
  bool scene_rune = false;
  double scene_yaw = 0.2;
  double scene_pitch = 0.1;
};

struct Armor
{
  int id = 0;
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
};

struct ArmorList
{
  int frame_id = -1;
  std::int64_t t = 0;
  int count = 0;
  std::array<Armor, kMaxArmors> items{};
};

struct RuneObs
{
  int frame_id = -1;
  std::int64_t t = 0;
  bool visible = false;
  double angle = 0;
};

struct GimbalPose
{
  double yaw = 0;
  double pitch = 0;
  double roll = 0;
  double bullet_speed = 0;
};

struct ChassisState
{
  double acc_x = 0;
  double acc_y = 0;
  double acc_z = 0;
};

struct RefereeState
{
  Mode mode = Mode::Idle;
  int right_down = 0;
};

struct OmniDetection
{
  int frame_id = -1;
  int source = -1;
  int count = 0;
  bool valid = false;
  double delta_yaw = 0;
  double delta_pitch = 0;
};

struct OmniDecision
{
  bool valid = false;
  int source = -1;
  double delta_yaw = 0;
  double delta_pitch = 0;
};

struct AimFsmState
{
  TrackState state = TrackState::Lost;
  int detect_count = 0;
  int lost_count = 0;
};

struct BuffFsmState
{
  BuffState state = BuffState::Lose;
  int lost_count = 0;
};

/// AimTracker → GimbalController。
struct AimTarget
{
  int frame_id = -1;
  std::int64_t t = 0;
  TrackState state = TrackState::Lost;
  bool imu_hit = false;
  double pose_yaw = 0;
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
  OmniDecision omni{};
};

/// BuffTracker → GimbalController。
struct BuffTarget
{
  int frame_id = -1;
  std::int64_t t = 0;
  BuffState state = BuffState::Lose;
  bool imu_hit = false;
  bool big = false;
  double yaw = 0;
  double pitch = 0;
};

struct Command
{
  CmdSource source = CmdSource::None;
  int frame_id = -1;
  bool control = false;
  bool shoot = false;
  double yaw = 0;
  double pitch = 0;
  std::uint64_t seq = 0;
};

struct TargetInfo
{
  bool valid = false;
  int frame_id = -1;
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
};

inline const char * to_string(Mode m)
{
  switch (m) {
    case Mode::Idle: return "idle";
    case Mode::AutoAim: return "auto_aim";
    case Mode::SmallBuff: return "small_buff";
    case Mode::BigBuff: return "big_buff";
  }
  return "?";
}

inline const char * to_string(TrackState s)
{
  switch (s) {
    case TrackState::Lost: return "lost";
    case TrackState::Detecting: return "detecting";
    case TrackState::Tracking: return "tracking";
    case TrackState::TempLost: return "temp_lost";
    case TrackState::Switching: return "switching";
  }
  return "?";
}

inline const char * to_string(BuffState s)
{
  switch (s) {
    case BuffState::Lose: return "lose";
    case BuffState::TemLose: return "tem_lose";
    case BuffState::Track: return "track";
  }
  return "?";
}

inline const char * to_string(CmdSource s)
{
  switch (s) {
    case CmdSource::None: return "none";
    case CmdSource::Aim: return "aim";
    case CmdSource::Buff: return "buff";
  }
  return "?";
}

/// 假时钟。HikCamera 每帧 +1 作为时间戳，UART 据此提前下发 IMU。
struct FakeClock
{
  std::atomic<std::int64_t> now{0};
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_TOPICS_HPP
