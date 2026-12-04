#include "sink_module.hpp"

#include <cstdio>

#include "application.hpp"

namespace param_app
{

SinkModule::SinkModule(Application & parent) : Base(parent) {}

void SinkModule::init()
{
  ekf_ = this->GlobalAccess::CreateGlobalBus<EkfParams, EkfCfg>();
  app_ = this->GlobalAccess::CreateGlobalBus<AppParams, AppCfg>();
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
    const EkfParams & ekf = ekf_.value();
    const AppParams & app = app_.value();
    std::printf(
      "cfg name=%s enabled=%d retry=%d radius=%.4f ids=", app.name.c_str(), app.enabled ? 1 : 0,
      app.retry, ekf.radius);
    for (std::size_t i = 0; i < ekf.ids.size(); ++i) {
      std::printf("%s%d", i ? "," : "", ekf.ids[i]);
    }
    std::printf("\n");
  }
  std::printf("n=%d y=%.4f\n", in->n, in->x);
}

}  // namespace param_app
