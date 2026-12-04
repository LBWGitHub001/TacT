#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_AIMER_MODULE_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_AIMER_MODULE_HPP

#include <atomic>
#include <cstddef>

#include "framework/preset/module/module.hpp"
#include "topics.hpp"

namespace continue_app
{

struct Application;

/// 瞄准，接续触发：紧跟在 Solver 之后，同一条线程。加一点弹道下坠补偿，发出本帧指令。
///
/// 本帧的 `Command` 在检测线程回到 `wait()` 之前就已经送到串口那一端。
struct AimerModule : tact::Module<
                       Application,
                       tact::ContinuationTrigger,
                       tact::InPort<Solved, SolveToAim>,
                       tact::OutPort<Command, AimToUart>>
{
  using Base = tact::Module<
    Application,
    tact::ContinuationTrigger,
    tact::InPort<Solved, SolveToAim>,
    tact::OutPort<Command, AimToUart>>;

  /// @param parent 装配根
  explicit AimerModule(Application & parent);

  std::atomic<int> runs{0};
  /// 最近一次发出的指令对应的帧号。
  std::atomic<int> last_sent_frame{-1};
  /// run 时 Application 的 `chain_in_flight` 非零的次数：说明本 run 嵌在检测线程那一圈里。
  std::atomic<int> nested_runs{0};
  /// 最近一次 run 所在线程。
  std::atomic<std::size_t> thread_tag{0};

  void run() override;

 private:
  int last_id_ = -1;
  long seq_ = 0;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_AIMER_MODULE_HPP
