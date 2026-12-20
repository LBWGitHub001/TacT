#include "aim_module.hpp"

#include "application.hpp"

namespace min_app
{

AimModule::AimModule(Application & parent) : Base(parent) {}

void AimModule::run()
{
  const DetectionList * det = this->Port::get<DetToAim>();
  if (det != nullptr) {
    last = *det;
  }
}

}  // namespace min_app
