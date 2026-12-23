#ifndef TACT_CORE_PLUGIN_PLUGIN_HPP
#define TACT_CORE_PLUGIN_PLUGIN_HPP

#include <type_traits>
#include <vector>

#include "tact/core/plugin/enable_bus.hpp"
#include "tact/core/plugin/enable_memory.hpp"
#include "tact/core/plugin/iplugin.hpp"
#include "tact/core/plugin/layer.hpp"

namespace tact::plugin_detail
{

template <typename Self, typename Layer>
constexpr void check_thread_layer()
{
  if constexpr (std::is_base_of_v<thread_capability, Self>) {
    if constexpr (std::is_same_v<Layer, layer::Device>) {
      static_assert(
        !std::is_same_v<Layer, layer::Device>, "[TACT-E3003] Device 申请框架调度线程");
    } else if constexpr (std::is_same_v<Layer, layer::Initial>) {
      static_assert(
        !std::is_same_v<Layer, layer::Initial>,
        "[TACT-E3005] Initial 声明不允许的运行能力");
    } else {
      static_assert(
        std::is_same_v<Layer, layer::Module>, "[TACT-E3010] 使用其他非法能力组合");
    }
  }
}

template <typename Self, typename Layer>
constexpr void check_trigger_layer()
{
  if constexpr (std::is_base_of_v<trigger_capability, Self>) {
    if constexpr (std::is_same_v<Layer, layer::Router>) {
      static_assert(
        !std::is_same_v<Layer, layer::Router>, "[TACT-E3004] Router 声明独立触发器");
    } else if constexpr (std::is_same_v<Layer, layer::Device>) {
      static_assert(
        !std::is_same_v<Layer, layer::Device>,
        "[TACT-E2006] 不允许调度的组件声明了触发器");
    } else if constexpr (std::is_same_v<Layer, layer::Initial>) {
      static_assert(
        !std::is_same_v<Layer, layer::Initial>,
        "[TACT-E3005] Initial 声明不允许的运行能力");
    } else {
      static_assert(
        std::is_same_v<Layer, layer::Module>,
        "[TACT-E2006] 不允许调度的组件声明了触发器");
    }
  }
}

}  // namespace tact::plugin_detail

namespace tact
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
  if constexpr (std::is_base_of_v<thread_capability, Self>) {
    out.push_back("thread");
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
  if constexpr (std::is_base_of_v<wire_capability, Self>) {
    out.push_back("wire");
  }
}

template <typename Layer>
constexpr const char * layer_label()
{
  if constexpr (std::is_same_v<Layer, layer::Application>) {
    return "Application";
  } else if constexpr (std::is_same_v<Layer, layer::Module>) {
    return "Module";
  } else if constexpr (std::is_same_v<Layer, layer::Process>) {
    return "Process";
  } else if constexpr (std::is_same_v<Layer, layer::Initial>) {
    return "Initial";
  } else if constexpr (std::is_same_v<Layer, layer::Router>) {
    return "Router";
  } else if constexpr (std::is_same_v<Layer, layer::Device>) {
    return "Device";
  } else {
    return "Plugin";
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
    static_cast<const GlobalMemoryBank *>(self)->each_slot_meta(
      [self, &out](
        const std::type_info & type,
        const std::type_info & topic,
        const MemoryBank::SlotMeta & meta) {
        out.push_back({
          meta.is_transform ? kBusTransform : kBusGlobal,
          &type,
          &topic,
          self,
          meta.is_static,
          meta.capacity});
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
/// @tparam Layer layer::Application / layer::Module / layer::Process / Initial / Router / Device
/// @tparam Mixins enable_port / enable_trigger / enable_thread / enable_memory / enable_bus 等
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
    check_thread_layer();
    check_trigger_layer();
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
  bool owns_thread() const override
  {
    return std::is_base_of_v<thread_capability, Plugin>;
  }

  const char * layer_name() const override { return plugin_detail::layer_label<Layer>(); }

  void collect_capabilities(std::vector<const char *> & out) const override
  {
    plugin_detail::fill_capabilities<Plugin>(out);
  }

  void collect_memories(std::vector<plugin_detail::MemoryInfo> & out) const override
  {
    plugin_detail::fill_memories(static_cast<const Plugin *>(this), out);
  }

 private:
  static constexpr void check_thread_layer()
  {
    plugin_detail::check_thread_layer<Plugin, Layer>();
  }

  static constexpr void check_trigger_layer()
  {
    plugin_detail::check_trigger_layer<Plugin, Layer>();
  }

  Parent & parent_;
};

/// 链顶：Parent 为 Highest，无 parent 实例。
template <typename Layer, typename... Mixins>
class Plugin<Highest, Layer, Mixins...> : public IPlugin, public Mixins...
{
 public:
  using ParentType = Highest;
  using LayerType = Layer;

  Plugin()
  {
    check_thread_layer();
    check_trigger_layer();
  }
  Plugin(const Plugin &) = delete;
  Plugin & operator=(const Plugin &) = delete;
  ~Plugin() override = default;

  /// @return 本组件（链顶实例）
  auto & highest() { return *this; }

  /// @return 本组件（链顶实例）
  const auto & highest() const { return *this; }

 protected:
  bool owns_thread() const override
  {
    return std::is_base_of_v<thread_capability, Plugin>;
  }

  const char * layer_name() const override { return plugin_detail::layer_label<Layer>(); }

  void collect_capabilities(std::vector<const char *> & out) const override
  {
    plugin_detail::fill_capabilities<Plugin>(out);
  }

  void collect_memories(std::vector<plugin_detail::MemoryInfo> & out) const override
  {
    plugin_detail::fill_memories(static_cast<const Plugin *>(this), out);
  }

 private:
  static constexpr void check_thread_layer()
  {
    plugin_detail::check_thread_layer<Plugin, Layer>();
  }

  static constexpr void check_trigger_layer()
  {
    plugin_detail::check_trigger_layer<Plugin, Layer>();
  }
};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_PLUGIN_HPP

