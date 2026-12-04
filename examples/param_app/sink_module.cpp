#include "sink_module.hpp"

#include <cstdio>

#include "application.hpp"

namespace param_app
{

SinkModule::SinkModule(Application & parent)
    : Base(parent),
      radius(this->GlobalAccess::Param<double>("ekf.outpost.radius")),
      ids(this->GlobalAccess::Param<std::vector<int>>("ekf.outpost.ids")),
      retry(this->GlobalAccess::ParamOr<int>("retry", 3)),
      enabled(this->GlobalAccess::Param<bool>("enabled")),
      name(this->GlobalAccess::Param<std::string>("name"))
{}

void SinkModule::run()
{
  const Sample * in = this->Port::get<FiltToSink>();
  if (in == nullptr) {
    return;
  }
  last = in->x;
  ++count;
  if (count == 1) {
    std::printf(
      "cfg name=%s enabled=%d retry=%d radius=%.4f ids=", name.c_str(), enabled ? 1 : 0, retry,
      radius);
    for (std::size_t i = 0; i < ids.size(); ++i) {
      std::printf("%s%d", i ? "," : "", ids[i]);
    }
    std::printf("\n");
  }
  std::printf("n=%d y=%.4f\n", in->n, in->x);
}

}  // namespace param_app
