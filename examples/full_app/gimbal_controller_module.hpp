#ifndef AUTO_AIM_EXAMPLES_FULL_APP_GIMBAL_CONTROLLER_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_GIMBAL_CONTROLLER_MODULE_HPP

#include <atomic>
#include <cstdint>
#include <mutex>

#include "bus_util.hpp"
#include "framework/preset/module/module.hpp"
#include "framework/preset/memory/memory.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 云台控制器。接续触发（阻塞型）：不开线程、不 wait，由上游 Tracker 的线程在 run() 返回后
/// 直接调用，同线程阻塞直到本 run() 返回。
///
/// 接续允许两个 InPort：自瞄 Tracker 和大符 Tracker 各自的线程都会进来，所以 run() 内部
/// 串行化。只处理「本模式对应、且还没消费过」的那个目标；模式不符的目标丢弃并计数。
/// 指令不走 Port，写进 GlobalMemory 的最新指令槽，由 UART 取走发出。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct GimbalControllerModule : tact::Module<
                                  App,
                                  tact::ContinuationTrigger,
                                  tact::InPort<AimTarget, AimToGimbal>,
                                  tact::InPort<BuffTarget, BuffToGimbal>>
{
  using Base = tact::Module<
    App,
    tact::ContinuationTrigger,
    tact::InPort<AimTarget, AimToGimbal>,
    tact::InPort<BuffTarget, BuffToGimbal>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;

  tact::GlobalBus<RefereeState, RefereeLatest> & referee;
  tact::GlobalBus<Command, LatestCommand> & command;
  PlanStage<GimbalControllerModule<App>> plan;

  std::atomic<int> runs{0};
  std::atomic<int> aim_cmds{0};
  std::atomic<int> buff_cmds{0};
  std::atomic<int> dropped{0};

  explicit GimbalControllerModule(App & app)
      : Base(app),
        referee(this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>()),
        command(this->GlobalAccess::template CreateGlobalBus<Command, LatestCommand>()),
        plan(*this)
  {}

  void run()
  {
    std::lock_guard<std::mutex> lock(mu_);
    runs.fetch_add(1);
    const Mode mode = get_latest(referee).value_or(RefereeState{}).mode;

    const AimTarget * aim = this->Port::template get<AimToGimbal>();
    if (aim != nullptr && aim->frame_id != last_aim_id_) {
      last_aim_id_ = aim->frame_id;
      if (mode == Mode::AutoAim) {
        emit(plan.process.apply(*aim));
        aim_cmds.fetch_add(1);
      } else {
        dropped.fetch_add(1);
      }
    }

    const BuffTarget * buff = this->Port::template get<BuffToGimbal>();
    if (buff != nullptr && buff->frame_id != last_buff_id_) {
      last_buff_id_ = buff->frame_id;
      if (mode == Mode::SmallBuff || mode == Mode::BigBuff) {
        emit(plan.process.apply(*buff));
        buff_cmds.fetch_add(1);
      } else {
        dropped.fetch_add(1);
      }
    }
  }

 private:
  void emit(Command c)
  {
    c.seq = ++seq_;
    put_latest(command, c);
  }

  std::mutex mu_;
  std::uint64_t seq_ = 0;
  int last_aim_id_ = -1;
  int last_buff_id_ = -1;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_GIMBAL_CONTROLLER_MODULE_HPP
