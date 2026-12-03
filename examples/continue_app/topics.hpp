#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_TOPICS_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_TOPICS_HPP

#include <cstddef>
#include <functional>
#include <thread>

namespace continue_app
{

// --- Port Topic（1-1）---------------------------------------------------------

struct CamToDet {};
struct DetToSolve {};
struct SolveToAim {};
struct AimToUart {};

// --- Bus Topic -----------------------------------------------------------------

/// GlobalBus：云台姿态，相机按帧号写，Solver 按帧号 at(t)。
struct PoseByTime {};

// --- 载荷 -----------------------------------------------------------------------

/// 假图像：描述这帧里装甲板相对云台的角度，不跑任何模型。
struct Frame
{
  int id = 0;
  bool armor_visible = true;
  double armor_yaw = 0.2;
  double armor_pitch = 0.1;
};

struct Pose
{
  double yaw = 0;
  double pitch = 0;
};

struct ArmorObs
{
  int frame_id = -1;
  bool valid = false;
  double yaw = 0;
  double pitch = 0;
  double distance = 0;
};

struct Solved
{
  int frame_id = -1;
  bool valid = false;
  bool imu_hit = false;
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

/// 当前线程的标记，测试用来比对各 Module 的 run 是不是跑在同一条线程上。
inline std::size_t this_thread_tag()
{
  return std::hash<std::thread::id>{}(std::this_thread::get_id());
}

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_TOPICS_HPP
