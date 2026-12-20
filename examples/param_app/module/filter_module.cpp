#include "filter_module.hpp"

#include <variant>

#include "application.hpp"

namespace param_app
{

FilterModule::FilterModule(Application & parent) : Base(parent) {}

void FilterModule::init()
{
  CREATE_GLOBAL_BUS(parameter_);
  r_yaw_ = &parameter_.value().get("ekf.r_yaw");
}

void FilterModule::run()
{
  const Sample * in = this->Port::get<tact::Topic<"RawSample">>();
  if (in == nullptr) {
    return;
  }
  const double r_yaw = std::get<double>(*r_yaw_);
  last += r_yaw * (in->x - last);
  Sample out;
  out.n = in->n;
  out.x = last;
  ++runs;
  this->Port::send<tact::Topic<"FilteredSample">>(std::move(out));
}

}  // namespace param_app
