#include "camera_module.hpp"

#include "application.hpp"

namespace min_app
{

CameraModule::CameraModule(Application & parent) : Base(parent) {}

void CameraModule::run()
{
  ImageFrame frame{next_id++};
  this->Port::send<CamToDet>(frame);
  this->Port::send<CamToRec>(frame);
}

}  // namespace min_app
