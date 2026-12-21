#include "camera_module.hpp"

#include "application.hpp"

namespace min_app
{

CameraModule::CameraModule(Application & parent) : Base(parent) {}

void CameraModule::run()
{
  ImageFrame frame{next_id++};
  tact::DataHandle<ImageFrame> h(std::move(frame));
  send<"RawImage">(h);
  send<"RecordImage">(h);
}

}  // namespace min_app
