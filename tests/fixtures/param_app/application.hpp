#ifndef REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP

#include <string>

#include "module/filter_module.hpp"
#include "module/sink_module.hpp"
#include "module/source_module.hpp"
#include "tact/tact.hpp"

namespace param_app
{

/// 参数表示例：Parameter 把 YAML 装进一张表，Source → Filter → Sink 只拿 ReadOnly。
struct Application : tact::Application<>
{
  tact::Parameter<Application> parameter;
  SourceModule source;
  FilterModule filter;
  SinkModule sink;

  Application();
  explicit Application(const std::string & config_path);
};

static_assert(
  tact::check_application<
    tact::Parameter<Application>, SourceModule, FilterModule, SinkModule>(),
  "param_app 端口必须 1-1");

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP
