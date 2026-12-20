#include "detector_module.hpp"

#include "application.hpp"

namespace continue_app
{

DetectorModule::DetectorModule(Application & parent)
    : Base(parent), solver(*this), aimer(*this)
{}

void DetectorModule::run()
{
  const Frame * frame = this->Port::get<tact::Topic<"RawImage">>();
  if (frame == nullptr || frame->id == last_id_) {
    return;
  }
  last_id_ = frame->id;
  thread_tag.store(this_thread_tag());
  runs.fetch_add(1);

  ArmorObs obs{};
  obs.frame_id = frame->id;
  obs.valid = frame->armor_visible;
  if (obs.valid) {
    obs.yaw = frame->armor_yaw;
    obs.pitch = frame->armor_pitch;
    obs.distance = 3.0;
  }
  const Solved solved = solver.apply(obs);
  Command cmd = aimer.apply(solved);
  this->Port::send<tact::Topic<"AimCommand">>(std::move(cmd));
  last_frame.store(frame->id);
}

}  // namespace continue_app
