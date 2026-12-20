#include "sink_module.hpp"

#include <cstdio>
#include <string>
#include <variant>
#include <vector>

#include "application.hpp"

namespace param_app
{

SinkModule::SinkModule(Application & parent) : Base(parent) {}

void SinkModule::init()
{
  CREATE_GLOBAL_BUS(parameter_);
  const tact::ParamTable & params = parameter_.value();
  name_ = &params.get("name");
  enabled_ = &params.get("enabled");
  retry_ = &params.get("retry");
  radius_ = &params.get("ekf.outpost.radius");
  ids_ = &params.get("ekf.outpost.ids");
}

void SinkModule::run()
{
  const Sample * in = this->Port::get<tact::Topic<"FilteredSample">>();
  if (in == nullptr) {
    return;
  }
  last = in->x;
  ++count;
  if (count == 1) {
    const std::vector<double> & ids = std::get<std::vector<double>>(*ids_);
    std::printf(
      "cfg name=%s enabled=%d retry=%d radius=%.4f ids=",
      std::get<std::string>(*name_).c_str(), std::get<bool>(*enabled_) ? 1 : 0,
      std::get<int>(*retry_), std::get<double>(*radius_));
    for (std::size_t i = 0; i < ids.size(); ++i) {
      std::printf("%s%.0f", i ? "," : "", ids[i]);
    }
    std::printf("\n");
  }
  std::printf("n=%d y=%.4f\n", in->n, in->x);
}

}  // namespace param_app
