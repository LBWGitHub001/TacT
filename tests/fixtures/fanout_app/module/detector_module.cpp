#include "detector_module.hpp"

#include <algorithm>

#include "application.hpp"

namespace fanout_app
{

DetectorModule::DetectorModule(Application & parent) : Base(parent) {}

void DetectorModule::run()
{
  const ImageFrame * image = this->Port::get<tact::Topic<"RawImage">>();
  if (image == nullptr || image->id == last_id_) {
    return;
  }
  last_id_ = image->id;
  runs.fetch_add(1);

  Detection out{};
  out.frame_id = image->id;
  out.count = std::min(image->scene_armors, kMaxArmors);
  if (out.count > 0) {
    out.yaw = 0.2;
    out.pitch = 0.1;
    out.distance = 3.0;
  }
  this->Port::send<tact::Topic<"ArmorObservations">>(std::move(out));
}

}  // namespace fanout_app
