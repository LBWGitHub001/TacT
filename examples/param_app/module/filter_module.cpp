#include "filter_module.hpp"

#include "application.hpp"

namespace param_app
{

FilterModule::FilterModule(Application & parent) : Base(parent) {}

void FilterModule::init()
{
  CREATE_GLOBAL_BUS(parameter_);
}

void FilterModule::run()
{
  const Sample * in = this->Port::get<SrcToFilt>();
  if (in == nullptr) {
    return;
  }
  const double r_yaw = parameter_.value().get<double>("ekf.r_yaw");
  last += r_yaw * (in->x - last);
  Sample out;
  out.n = in->n;
  out.x = last;
  ++runs;
  this->Port::send<FiltToSink>(std::move(out));
}

}  // namespace param_app
