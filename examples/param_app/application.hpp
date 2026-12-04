#ifndef REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP

#include <string>

#include "filter_module.hpp"
#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/para_server.hpp"
#include "framework/preset/module/application.hpp"
#include "sink_module.hpp"
#include "source_module.hpp"

namespace param_app
{

struct Application;

/// 预设参数服务。构造期载入 YAML，并按 Topic 发布到 GlobalBus。
///
/// 必须是 Application 的第一个 Module 成员，消费者构造时 Bus 里已经有值。
struct Server : tact::ParaServer<Application>
{
  /// 内嵌 YAML，给结构图 dump 和默认启动用。
  explicit Server(Application & app);

  /// @param path 配置文件路径
  Server(Application & app, const std::string & path);
};

/// 参数表示例：ParaServer 发布，Source → Filter → Sink 只拿 ReadOnly。
struct Application : tact::Application<>
{
  Server server;
  SourceModule source;
  FilterModule filter;
  SinkModule sink;

  Application();
  explicit Application(const std::string & config_path);
};

static_assert(
  tact::check_application<SourceModule, FilterModule, SinkModule>(), "param_app 端口必须 1-1");

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP
