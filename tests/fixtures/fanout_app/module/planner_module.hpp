#ifndef REFACTOR_EXAMPLES_FANOUT_APP_PLANNER_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_PLANNER_MODULE_HPP

#include <atomic>
#include <chrono>

#include "tact/tact.hpp"
#include "types.hpp"

namespace fanout_app
{

struct Application;

/// 规划（对应 standard_mpc 的 plan_thread）：Timer 每 10ms 轮询 InPort 里的最新目标，
/// 不等输入。相机暂停后仍会按周期重复规划最后一个目标，所以输出条数可以多于帧数。
///
/// 这是“轮询最新值”型消费者：InPort 只当槽读，不当门铃听。
struct PlannerModule : tact::Module<Application, tact::Timer<10, std::chrono::milliseconds>,
                                    tact::InPort<TargetFrame, tact::Topic<"TrackedTarget">>,
                                    tact::OutPort<Command, tact::Topic<"AimCommand">>>
{
  using Base = tact::Module<Application, tact::Timer<10, std::chrono::milliseconds>,
                            tact::InPort<TargetFrame, tact::Topic<"TrackedTarget">>,
                            tact::OutPort<Command, tact::Topic<"AimCommand">>>;

  /// @param parent 装配根
  explicit PlannerModule(Application & parent);

  /// 周期计数（含没有目标的空转）。
  std::atomic<int> runs{0};
  /// 实际发出的指令条数。
  std::atomic<int> planned{0};
  /// 目标帧号和上一次相同的重复规划条数。
  std::atomic<int> stale_replans{0};
  /// 规划过的不同帧号序列。
  FrameLog frame_ids;

  void run() override;

 private:
  int last_frame_ = -1;
  long seq_ = 0;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_PLANNER_MODULE_HPP
