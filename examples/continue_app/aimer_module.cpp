#include "aimer_module.hpp"

#include "application.hpp"

namespace continue_app
{

AimerModule::AimerModule(Application & parent) : Base(parent) {}

void AimerModule::run()
{
  const Solved * solved = this->Port::get<SolveToAim>();
  if (solved == nullptr || solved->frame_id == last_id_) {
    return;
  }
  last_id_ = solved->frame_id;
  thread_tag.store(this_thread_tag());
  runs.fetch_add(1);
  if (this->parent().chain_in_flight.load() > 0) {
    nested_runs.fetch_add(1);
  }

  Command cmd{};
  cmd.frame_id = solved->frame_id;
  cmd.control = solved->valid;
  if (solved->valid) {
    cmd.yaw = solved->yaw;
    // 假弹道：距离越远抬得越高。
    cmd.pitch = solved->pitch + 0.01 * solved->distance;
  }
  cmd.seq = ++seq_;
  this->Port::send<AimToUart>(cmd);
  last_sent_frame.store(solved->frame_id);
}

}  // namespace continue_app
