#include "sink_module.hpp"

#include <cstdio>
#include <string>
#include <vector>

#include "application.hpp"

namespace param_app
{

SinkModule::SinkModule(Application & parent) : Base(parent) {}

void SinkModule::init()
{
  CREATE_GLOBAL_BUS(parameter_);
}

void SinkModule::run()
{
  const Sample * in = this->Port::get<FiltToSink>();
  if (in == nullptr) {
    return;
  }
  last = in->x;
  ++count;
  if (count == 1) {
    const tact::ParamTable & params = parameter_.value();
    const std::vector<double> ids = params.get<std::vector<double>>("ekf.outpost.ids");
    std::printf(
      "cfg name=%s enabled=%d retry=%d radius=%.4f ids=",
      params.get<std::string>("name").c_str(), params.get<bool>("enabled") ? 1 : 0,
      params.get<int>("retry"), params.get<double>("ekf.outpost.radius"));
    for (std::size_t i = 0; i < ids.size(); ++i) {
      std::printf("%s%.0f", i ? "," : "", ids[i]);
    }
    std::printf("\n");
  }
  std::printf("n=%d y=%.4f\n", in->n, in->x);
}

}  // namespace param_app
