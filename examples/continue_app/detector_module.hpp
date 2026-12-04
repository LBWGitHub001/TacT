#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_DETECTOR_MODULE_HPP

#include <atomic>
#include <cstddef>

#include "framework/preset/module/module.hpp"
#include "topics.hpp"

namespace continue_app
{

struct Application;

/// 假检测，输入触发：占一条会等门铃的线程。这条线程同时是后面两个接续的宿主。
/// 按帧号去重，重复 run 不重发。
struct DetectorModule : tact::Module<
                          Application,
                          tact::InputTrigger,
                          tact::InPort<Frame, CamToDet>,
                          tact::OutPort<ArmorObs, DetToSolve>>
{
  using Base = tact::Module<
    Application,
    tact::InputTrigger,
    tact::InPort<Frame, CamToDet>,
    tact::OutPort<ArmorObs, DetToSolve>>;

  /// @param parent 装配根
  explicit DetectorModule(Application & parent);

  std::atomic<int> runs{0};
  /// 最近一次处理的帧号。
  std::atomic<int> last_frame{-1};
  /// 最近一次 run 所在线程。
  std::atomic<std::size_t> thread_tag{0};

  void run() override;

 private:
  int last_id_ = -1;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_DETECTOR_MODULE_HPP
