#include "planner_module.hpp"

#include "application.hpp"

namespace fanout_app
{

PlannerModule::PlannerModule(Application & parent) : Base(parent) {}

void PlannerModule::run()
{
  runs.fetch_add(1);
  const TargetFrame * target = this->Port::get<tact::Topic<"TrackedTarget">>();
  if (target == nullptr) {
    return;
  }
  if (target->frame_id == last_frame_) {
    stale_replans.fetch_add(1);
  } else {
    last_frame_ = target->frame_id;
    frame_ids.push(target->frame_id);
  }

  Command cmd{};
  cmd.frame_id = target->frame_id;
  cmd.control = target->valid;
  cmd.yaw = target->valid ? target->yaw : 0.0;
  cmd.pitch = target->valid ? target->pitch : 0.0;
  cmd.seq = ++seq_;
  this->Port::send<tact::Topic<"AimCommand">>(std::move(cmd));
  planned.fetch_add(1);
}

}  // namespace fanout_app
