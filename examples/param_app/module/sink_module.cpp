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
    const auto & ids = std::get<std::vector<double>>(params.get("ekf.outpost.ids"));
    std::printf(
      "cfg name=%s enabled=%d retry=%d radius=%.4f ids=",
      std::get<std::string>(params.get("name")).c_str(),
      std::get<bool>(params.get("enabled")) ? 1 : 0, std::get<int>(params.get("retry")),
      std::get<double>(params.get("ekf.outpost.radius")));
    for (std::size_t i = 0; i < ids.size(); ++i) {
      std::printf("%s%.0f", i ? "," : "", ids[i]);
    }
    std::printf("\n");
  }
  std::printf("n=%d y=%.4f\n", in->n, in->x);
}

}  // namespace param_app
