#include "detector_module.hpp"

#include "application.hpp"

namespace continue_app
{

DetectorModule::DetectorModule(Application & parent) : Base(parent) {}

void DetectorModule::run()
{
  const Frame * frame = this->Port::get<CamToDet>();
  if (frame == nullptr || frame->id == last_id_) {
    return;
  }
  last_id_ = frame->id;
  thread_tag.store(this_thread_tag());
  runs.fetch_add(1);

  ArmorObs out{};
  out.frame_id = frame->id;
  out.valid = frame->armor_visible;
  if (out.valid) {
    out.yaw = frame->armor_yaw;
    out.pitch = frame->armor_pitch;
    out.distance = 3.0;
  }
  this->Port::send<DetToSolve>(out);
  last_frame.store(frame->id);
}

}  // namespace continue_app
