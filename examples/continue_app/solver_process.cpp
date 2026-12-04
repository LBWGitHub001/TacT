#include "solver_process.hpp"

#include "application.hpp"
#include "detector_module.hpp"
#include "tact/tact.hpp"

namespace continue_app
{

SolverProcess::SolverProcess(DetectorModule & parent) : Base(parent) {}

void SolverProcess::init()
{
  pose_ = &this->GlobalAccess::CreateGlobalBus<Pose, PoseByTime>();
}

Solved SolverProcess::apply(const ArmorObs & obs)
{
  thread_tag.store(this_thread_tag());
  runs.fetch_add(1);

  Pose pose{};
  bool hit = false;
  if (const auto handle = pose_->at(tact::Timestamp{obs.frame_id})) {
    pose = *handle->get();
    hit = true;
  }
  (hit ? imu_hits : imu_misses).fetch_add(1);

  Solved out{};
  out.frame_id = obs.frame_id;
  out.valid = obs.valid;
  out.imu_hit = hit;
  out.yaw = pose.yaw + obs.yaw;
  out.pitch = pose.pitch + obs.pitch;
  out.distance = obs.distance;
  return out;
}

}  // namespace continue_app
