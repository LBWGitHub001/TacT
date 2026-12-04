#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_SOLVER_MODULE_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_SOLVER_MODULE_HPP

#include <atomic>
#include <cstddef>

#include "framework/core/memory/bus.hpp"
#include "framework/preset/module/module.hpp"
#include "topics.hpp"

namespace continue_app
{

struct Application;

/// 解算，接续触发：不占线程、不 wait，由检测线程在 `detector.run()` 返回后紧接着调用。
/// 读刚送到的装甲板，用同一帧号 `at(t)` 取云台姿态，解出世界系角度。
struct SolverModule : tact::Module<
                        Application,
                        tact::ContinuationTrigger,
                        tact::InPort<ArmorObs, DetToSolve>,
                        tact::OutPort<Solved, SolveToAim>>
{
  using Base = tact::Module<
    Application,
    tact::ContinuationTrigger,
    tact::InPort<ArmorObs, DetToSolve>,
    tact::OutPort<Solved, SolveToAim>>;

  /// @param parent 装配根
  explicit SolverModule(Application & parent);

  std::atomic<int> runs{0};
  std::atomic<int> imu_hits{0};
  std::atomic<int> imu_misses{0};
  /// 最近一次 run 所在线程。
  std::atomic<std::size_t> thread_tag{0};

  void run() override;

 private:
  tact::GlobalBus<Pose, PoseByTime> & pose_;
  int last_id_ = -1;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_SOLVER_MODULE_HPP
