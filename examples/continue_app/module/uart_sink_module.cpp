#include "uart_sink_module.hpp"

#include "application.hpp"

namespace continue_app
{

UartSinkModule::UartSinkModule(Application & parent) : Base(parent) {}

std::vector<Command> UartSinkModule::sent_log() const
{
  std::lock_guard<std::mutex> lock(mu_);
  return log_;
}

void UartSinkModule::run()
{
  const Command * cmd = this->Port::get<tact::Topic<"AimCommand">>();
  if (cmd == nullptr || cmd->seq == last_seq_) {
    return;
  }
  last_seq_ = cmd->seq;
  thread_tag.store(this_thread_tag());
  {
    std::lock_guard<std::mutex> lock(mu_);
    log_.push_back(*cmd);
  }
  sent.fetch_add(1);
}

}  // namespace continue_app
