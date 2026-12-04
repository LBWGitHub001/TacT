#include "camera_module.hpp"

#include "application.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/memory.hpp"

namespace fanout_app
{

CameraModule::CameraModule(Application & parent)
    : Base(parent), images_(this->GlobalAccess::CreateGlobalBus<ImageFrame, ImageByTime>())
{}

void CameraModule::run()
{
  if (!enabled.load()) {
    return;
  }
  ImageFrame frame{};
  frame.id = next_id.fetch_add(1);
  frame.scene_armors = scene_armors.load();
  images_.put(tact::Timestamp{frame.id}, frame);
  this->Port::send<CamToDet>(frame);
}

}  // namespace fanout_app
