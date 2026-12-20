#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_DETECTOR_MODULE_HPP

#include <atomic>
#include <cstddef>

#include "aimer_process.hpp"
#include "solver_process.hpp"
#include "tact/tact.hpp"
#include "types.hpp"

namespace continue_app
{

struct Application;

/// 假检测，输入触发。同线程上接 Solver / Aimer 两个 Process，再 send 给串口。
struct DetectorModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                                     tact::InPort<Frame, tact::Topic<"RawImage">>,
                                     tact::OutPort<Command, tact::Topic<"AimCommand">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                            tact::InPort<Frame, tact::Topic<"RawImage">>,
                            tact::OutPort<Command, tact::Topic<"AimCommand">>>;

  /// @param parent 装配根
  explicit DetectorModule(Application & parent);

  SolverProcess solver;
  AimerProcess aimer;

  std::atomic<int> runs{0};
  std::atomic<int> last_frame{-1};
  std::atomic<std::size_t> thread_tag{0};

  void run() override;

 private:
  int last_id_ = -1;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_DETECTOR_MODULE_HPP
