#include "camera_module.hpp"

#include "application.hpp"

namespace min_app
{

CameraModule::CameraModule(Application & parent) : Base(parent) {}

void CameraModule::run()
{
  ImageFrame frame{next_id++};
  tact::DataHandle<ImageFrame> h(std::move(frame));
  this->Port::send<tact::Topic<"RawImage">>(h);
  this->Port::send<tact::Topic<"RecordImage">>(h);
}

}  // namespace min_app
