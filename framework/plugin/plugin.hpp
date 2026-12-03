#ifndef REFACTOR_FRAMEWORK_PLUGIN_PLUGIN_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_PLUGIN_HPP

#include <thread>
#include <type_traits>
#include <vector>

#include "framework/plugin/enable_bus.hpp"
#include "framework/plugin/enable_memory.hpp"
#include "framework/plugin/enable_wire.hpp"
#include "framework/plugin/iplugin.hpp"
#include "framework/plugin/layer.hpp"

namespace refactor
{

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
  Application(const Application &) = delete;
  Application & operator=(const Application &) = delete;

  /// 给每个 `owns_thread()` 的子 Module 开一条线程跑 `spin()`，阻塞到
  /// `request_stop` 再 join。接续 Module 不开线程。
  void spin() override
  {
    std::vector<std::thread> threads;
    for (IPlugin * child : this->children()) {
      if (child->owns_thread()) {
        threads.emplace_back([child] { child->spin(); });
      }
    }
    this->wait_until_stop();
    for (IPlugin * child : this->children()) {
      child->request_stop();
    }
    for (std::thread & th : threads) {
      th.join();
    }
  }
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_PLUGIN_HPP
