#include "camera_module.hpp"

#include "application.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/memory.hpp"

namespace continue_app
{

CameraModule::CameraModule(Application & parent)
    : Base(parent), pose_(this->GlobalAccess::CreateGlobalBus<Pose, PoseByTime>())
{}

void CameraModule::run()
{
  if (!enabled.load()) {
    return;
  }
  Frame frame{};
  frame.id = next_id.fetch_add(1);
  frame.armor_visible = armor_visible.load();
  pose_.put(tact::Timestamp{frame.id}, Pose{0.1, 0.0});
  this->Port::send<CamToDet>(frame);
}

}  // namespace continue_app
