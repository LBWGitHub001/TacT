#include "recorder_module.hpp"

#include "application.hpp"

namespace min_app
{

RecorderModule::RecorderModule(Application & parent) : Base(parent) {}

void RecorderModule::run()
{
  const ImageFrame * image = this->Port::get<tact::Topic<"RecordImage">>();
  if (image != nullptr) {
    last_id = image->id;
  }
}

}  // namespace min_app
