#include "solver_module.hpp"

#include "application.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/memory.hpp"

namespace continue_app
{

SolverModule::SolverModule(Application & parent)
    : Base(parent), pose_(this->GlobalAccess::CreateGlobalBus<Pose, PoseByTime>())
{}

void SolverModule::run()
{
  const ArmorObs * obs = this->Port::get<DetToSolve>();
  if (obs == nullptr || obs->frame_id == last_id_) {
    return;
  }
  last_id_ = obs->frame_id;
  thread_tag.store(this_thread_tag());
  runs.fetch_add(1);

  Pose pose{};
  bool hit = false;
  if (const auto handle = pose_.at(tact::Timestamp{obs->frame_id})) {
    pose = *handle->get();
    hit = true;
  }
  (hit ? imu_hits : imu_misses).fetch_add(1);

  Solved out{};
  out.frame_id = obs->frame_id;
  out.valid = obs->valid;
  out.imu_hit = hit;
  out.yaw = pose.yaw + obs->yaw;
  out.pitch = pose.pitch + obs->pitch;
  out.distance = obs->distance;
  this->Port::send<SolveToAim>(out);
}

}  // namespace continue_app
