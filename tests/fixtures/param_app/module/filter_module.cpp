#include "filter_module.hpp"

#include <variant>

#include "application.hpp"

namespace param_app
{

FilterModule::FilterModule(Application & parent) : Base(parent) {}

void FilterModule::init()
{
  InitBus(parameter_);
  r_yaw_ = &parameter_.value().get("ekf.r_yaw");
}

void FilterModule::run()
{
  const Sample * in = get<"RawSample">();
  if (in == nullptr) {
    return;
  }
  const double r_yaw = std::get<double>(*r_yaw_);
  last += r_yaw * (in->x - last);
  Sample out;
  out.n = in->n;
  out.x = last;
  ++runs;
  send<"FilteredSample">(std::move(out));
}

}  // namespace param_app
