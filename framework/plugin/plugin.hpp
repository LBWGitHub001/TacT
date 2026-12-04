#ifndef REFACTOR_FRAMEWORK_PLUGIN_PLUGIN_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_PLUGIN_HPP

#include <string>
#include <type_traits>
#include <vector>

#include "framework/plugin/enable_bus.hpp"
#include "framework/plugin/enable_memory.hpp"
#include "framework/plugin/enable_wire.hpp"
#include "framework/plugin/iplugin.hpp"
#include "framework/plugin/layer.hpp"

namespace ckyf
{

namespace plugin_detail
{

/// 按基类列出本 Plugin 打开的能力名。
///
/// @tparam Self 具体 Plugin 类型
/// @param out 追加目标
template <typename Self>
void fill_capabilities(std::vector<const char *> & out)
{
  if constexpr (std::is_base_of_v<port_capability, Self>) {
    out.push_back("port");
  }
  if constexpr (std::is_base_of_v<trigger_capability, Self>) {
    out.push_back("trigger");
  }
  if constexpr (std::is_base_of_v<enable_memory<Global>, Self>) {
    out.push_back("memory.global");
  }
  if constexpr (std::is_base_of_v<enable_memory<Local>, Self>) {
    out.push_back("memory.local");
  }
  if constexpr (std::is_base_of_v<bus_capability<Global>, Self>) {
    out.push_back("bus.global");
  }
  if constexpr (std::is_base_of_v<bus_capability<Local>, Self>) {
    out.push_back("bus.local");
  }
  if constexpr (std::is_base_of_v<enable_wire, Self>) {
    out.push_back("wire");
  }
}

/// 把本节点 Bank 里的槽写成 MemoryInfo。
///
/// @tparam Self 具体 Plugin 类型
/// @param self 本节点
/// @param out 追加目标
template <typename Self>
void fill_memories(const Self * self, std::vector<MemoryInfo> & out)
{
  if constexpr (std::is_base_of_v<GlobalMemoryBank, Self>) {
    static_cast<const GlobalMemoryBank *>(self)->each_slot(
      [self, &out](const std::type_info & type, const std::type_info & topic) {
        out.push_back({kBusGlobal, &type, &topic, self});
      });
  }
  if constexpr (std::is_base_of_v<LocalMemoryBank, Self>) {
    static_cast<const LocalMemoryBank *>(self)->each_slot(
      [self, &out](const std::type_info & type, const std::type_info & topic) {
        out.push_back({kBusLocal, &type, &topic, self});
      });
  }
}

}  // namespace plugin_detail

/// 组件聚合器。一切装配单位都是某种 Plugin，差别只在层级、上层与打开的能力。
///
/// enable_* 不再继承 IPlugin，避免菱形。本类型继承 IPlugin 与各能力。
///
/// @tparam Parent 上层组件，或 Highest
/// @tparam Layer layer::Application / layer::Module / layer::Stage
/// @tparam Mixins enable_port / enable_trigger / enable_memory / enable_bus 等
template <typename Parent, typename Layer, typename... Mixins>
class Plugin : public IPlugin, public Mixins...
{
 public:
  using ParentType = Parent;
  using LayerType = Layer;

  /// @param parent 直接上层组件
  explicit Plugin(Parent & parent) : parent_(parent)
  {
    // 成员声明时 Parent 可能还不完整（App 含 Module<App>），故放在构造里检查。
    static_assert(std::is_base_of_v<IPlugin, Parent>, "Parent 必须是组件");
    parent.add_child(*this);
  }
  Plugin(const Plugin &) = delete;
  Plugin & operator=(const Plugin &) = delete;

  /// 从父节点的子表摘掉。成员析构时父 Application / Module 仍在。
  ~Plugin() override { parent_.remove_child(*this); }

  /// @return 直接上层
  Parent & parent() { return parent_; }

  /// @return 直接上层
  const Parent & parent() const { return parent_; }

  /// @return 链顶 Application 实例
  auto & highest() { return parent_.highest(); }

  /// @return 链顶 Application 实例
  const auto & highest() const { return parent_.highest(); }

 protected:
  const char * layer_name() const override
  {
    if constexpr (std::is_same_v<Layer, layer::Application>) {
      return "Application";
    } else if constexpr (std::is_same_v<Layer, layer::Module>) {
      return "Module";
    } else if constexpr (std::is_same_v<Layer, layer::Stage>) {
      return "Stage";
    } else {
      return "Plugin";
    }
  }

  void collect_capabilities(std::vector<const char *> & out) const override
  {
    plugin_detail::fill_capabilities<Plugin>(out);
  }

  void collect_memories(std::vector<plugin_detail::MemoryInfo> & out) const override
  {
    plugin_detail::fill_memories(static_cast<const Plugin *>(this), out);
  }

 private:
  Parent & parent_;
};

/// 链顶：Parent 为 Highest，无 parent 实例。
template <typename Layer, typename... Mixins>
class Plugin<Highest, Layer, Mixins...> : public IPlugin, public Mixins...
{
 public:
  using ParentType = Highest;
  using LayerType = Layer;

  Plugin() = default;
  Plugin(const Plugin &) = delete;
  Plugin & operator=(const Plugin &) = delete;
  ~Plugin() override = default;

  /// @return 本组件（链顶实例）
  auto & highest() { return *this; }

  /// @return 本组件（链顶实例）
  const auto & highest() const { return *this; }

 protected:
  const char * layer_name() const override
  {
    if constexpr (std::is_same_v<Layer, layer::Application>) {
      return "Application";
    } else if constexpr (std::is_same_v<Layer, layer::Module>) {
      return "Module";
    } else if constexpr (std::is_same_v<Layer, layer::Stage>) {
      return "Stage";
    } else {
      return "Plugin";
    }
  }

  void collect_capabilities(std::vector<const char *> & out) const override
  {
    plugin_detail::fill_capabilities<Plugin>(out);
  }

  void collect_memories(std::vector<plugin_detail::MemoryInfo> & out) const override
  {
    plugin_detail::fill_memories(static_cast<const Plugin *>(this), out);
  }
};

/// App 层组件：全局 Memory + GlobalBus + 本实例上的 Port 接线表。
///
/// 自身作为 enable_bus 的 CRTP Derived。`enable_wire` 把 PortBank 挂在本对象上，
/// 两个 Application 实例互不抢 Topic。
///
/// @tparam Extra 额外 mixin
template <typename... Extra>
class Application : public Plugin<
                      Highest,
                      layer::Application,
                      enable_memory<Global>,
                      enable_bus<Application<Extra...>, Global>,
                      enable_wire,
                      Extra...>
{
 public:
  Application() = default;

  /// 带配置路径构造：先把参数载入 `enable_params`，之后成员 Module 才构造，所以 Module
  /// 构造期就能取到参数。只有 `Extra...` 含 `enable_params` 时可用。
  ///
  /// @tparam Path 可转成 `std::string` 的路径类型
  /// @param config_path 配置文件路径，按原样打开
  /// @throws std::runtime_error 文件不存在或 YAML 语法错误
  template <
    typename Path,
    typename = std::enable_if_t<std::is_constructible_v<std::string, const Path &>>>
  explicit Application(const Path & config_path)
  {
    static_assert(
      (std::is_base_of_v<params_capability, Extra> || ...),
      "Application(config_path) 需要 Extra 里含 enable_params");
    this->load_config(std::string(config_path));
  }

  Application(const Application &) = delete;
  Application & operator=(const Application &) = delete;

  /// 给需要独立线程的子 Module 各开一条线程跑 `spin()`，阻塞到
  /// `request_stop` 再 join。接续 Module 不开线程。
  void spin() override { this->spin_threaded_children(); }
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_PLUGIN_PLUGIN_HPP
