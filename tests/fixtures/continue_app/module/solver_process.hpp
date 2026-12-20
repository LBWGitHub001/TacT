#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_SOLVER_PROCESS_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_SOLVER_PROCESS_HPP

#include <atomic>
#include <cstddef>

#include "tact/tact.hpp"
#include "types.hpp"

namespace continue_app
{

struct DetectorModule;

/// 解算过程：挂在 Detector 上，用同一帧号 `at(t)` 取云台姿态。
struct SolverProcess : tact::Process<DetectorModule>
{
  using Base = tact::Process<DetectorModule>;
  using typename Base::GlobalAccess;

  explicit SolverProcess(DetectorModule & parent);

  void init() override;

  std::atomic<int> runs{0};
  std::atomic<int> imu_hits{0};
  std::atomic<int> imu_misses{0};
  std::atomic<std::size_t> thread_tag{0};

  Solved apply(const ArmorObs & obs);

 private:
  tact::GlobalBus<Pose, tact::Topic<"GimbalPose">> * pose_ = nullptr;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_SOLVER_PROCESS_HPP
