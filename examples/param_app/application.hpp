#ifndef REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP

#include <string>

#include "filter_module.hpp"
#include "framework/check/check_application.hpp"
#include "framework/plugin/enable_params.hpp"
#include "framework/plugin/plugin.hpp"
#include "sink_module.hpp"
#include "source_module.hpp"

namespace param_app
{

/// 参数表示例：Source → Filter → Sink。
///
/// `enable_params` 从 YAML 载入只读键值表。Module 在构造期用
/// `this->GlobalAccess::Param<T>(key)` 取 `const T &` 存成成员，热路径直接读引用。
///
/// 三个 Module 包在 `Pipeline` 里，保证参数表先于它们构造：
/// - 默认构造走内嵌配置（结构图 dump 不需要文件）
/// - `Application(path)` 从文件载入
struct Application : ckyf::Application<ckyf::enable_params>
{
  struct Pipeline
  {
    SourceModule source;
    FilterModule filter;
    SinkModule sink;

    /// @param app 已载入参数的装配根
    explicit Pipeline(Application & app) : source(app), filter(app), sink(app) {}
  };

  Pipeline pipe;

  Application();
  explicit Application(const std::string & config_path);

  SourceModule & source() { return pipe.source; }
  FilterModule & filter() { return pipe.filter; }
  SinkModule & sink() { return pipe.sink; }
  const SourceModule & source() const { return pipe.source; }
  const FilterModule & filter() const { return pipe.filter; }
  const SinkModule & sink() const { return pipe.sink; }
};

static_assert(
  ckyf::check_application<SourceModule, FilterModule, SinkModule>(), "param_app 端口必须 1-1");

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_APPLICATION_HPP
