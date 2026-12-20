#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_UART_SINK_MODULE_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_UART_SINK_MODULE_HPP

#include <atomic>
#include <cstddef>
#include <mutex>
#include <vector>

#include "tact/tact.hpp"
#include "types.hpp"

namespace continue_app
{

struct Application;

/// 假串口出口，输入触发：有自己的线程，模拟串口发送。指令已经在检测线程上算完，
/// 这里只负责记下来。按 seq 去重。
struct UartSinkModule : tact::Module<
                          Application,
                          tact::InputTrigger<tact::Topic<"AimToUart">>,
                          tact::InPort<Command, tact::Topic<"AimToUart">>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<tact::Topic<"AimToUart">>, tact::InPort<Command, tact::Topic<"AimToUart">>>;

  /// @param parent 装配根
  explicit UartSinkModule(Application & parent);

  std::atomic<int> sent{0};
  /// 最近一次 run 所在线程。
  std::atomic<std::size_t> thread_tag{0};

  /// @return 已发出的指令副本
  std::vector<Command> sent_log() const;

  void run() override;

 private:
  mutable std::mutex mu_;
  std::vector<Command> log_;
  long last_seq_ = 0;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_UART_SINK_MODULE_HPP
