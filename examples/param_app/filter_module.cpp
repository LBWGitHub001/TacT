#include "filter_module.hpp"

#include "application.hpp"

namespace param_app
{

FilterModule::FilterModule(Application & parent)
    : Base(parent), r_yaw(this->GlobalAccess::ParamSection("ekf").get<double>("r_yaw"))
{}

void FilterModule::run()
{
  const Sample * in = this->Port::get<SrcToFilt>();
  if (in == nullptr) {
    return;
  }
  last += r_yaw * (in->x - last);
  Sample out;
  out.n = in->n;
  out.x = last;
  ++runs;
  this->Port::send<FiltToSink>(out);
}

}  // namespace param_app
