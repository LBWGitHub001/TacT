#include "camera_module.hpp"

#include "application.hpp"
#include "tact/tact.hpp"

namespace fanout_app
{

CameraModule::CameraModule(Application & parent) : Base(parent) {}

void CameraModule::init()
{
  InitBus(images_);
}

void CameraModule::run()
{
  if (!enabled.load()) {
    return;
  }
  ImageFrame frame{};
  frame.id = next_id.fetch_add(1);
  frame.scene_armors = scene_armors.load();
  images_->put(tact::Timestamp{frame.id}, frame);
  send<"RawImage">(std::move(frame));
}

}  // namespace fanout_app
