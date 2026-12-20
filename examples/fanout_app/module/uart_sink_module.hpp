#ifndef REFACTOR_EXAMPLES_FANOUT_APP_UART_SINK_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_UART_SINK_MODULE_HPP

#include <atomic>
#include <mutex>
#include <vector>

#include "tact/tact.hpp"
#include "types.hpp"

namespace fanout_app
{

struct Application;

/// 假串口出口：收到的指令记进日志，代替真实 cboard.send。按 seq 去重。
struct UartSinkModule : tact::Module<
                          Application,
                          tact::InputTrigger<tact::Topic<"PlanToUart">>,
                          tact::InPort<Command, tact::Topic<"PlanToUart">>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<tact::Topic<"PlanToUart">>, tact::InPort<Command, tact::Topic<"PlanToUart">>>;

  /// @param parent 装配根
  explicit UartSinkModule(Application & parent);

  std::atomic<int> sent{0};

  /// @return 已发出的指令副本
  std::vector<Command> sent_log() const;

  void run() override;

 private:
  mutable std::mutex mu_;
  std::vector<Command> log_;
  long last_seq_ = 0;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_UART_SINK_MODULE_HPP
