#include "aim_module.hpp"

#include "application.hpp"

namespace min_app
{

AimModule::AimModule(Application & parent) : Base(parent) {}

void AimModule::run()
{
  const DetectionList * det = this->Port::get<tact::Topic<"ArmorObservations">>();
  if (det != nullptr) {
    last = *det;
  }
}

}  // namespace min_app
