#include "filter_module.hpp"

#include "application.hpp"

namespace param_app
{

FilterModule::FilterModule(Application & parent) : Base(parent) {}

void FilterModule::init()
{
  parameter_ = this->GlobalAccess::CreateGlobalBus<EkfParams, EkfCfg>();
}

void FilterModule::run()
{
  const Sample * in = this->Port::get<SrcToFilt>();
  if (in == nullptr) {
    return;
  }
  const double r_yaw = parameter_.value().r_yaw;
  last += r_yaw * (in->x - last);
  Sample out;
  out.n = in->n;
  out.x = last;
  ++runs;
  this->Port::send<FiltToSink>(out);
}

}  // namespace param_app
