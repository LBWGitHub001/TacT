#ifndef TACT_COMPONENT_ROUTER_HPP
#define TACT_COMPONENT_ROUTER_HPP

#include <vector>

#include "tact/core/check/check_module.hpp"
#include "tact/core/plugin/dependencies.hpp"
#include "tact/core/plugin/enable_port.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/port/ports.hpp"

namespace tact
{

/// 端口合并 / 分发组件。有 Port，无 Trigger、无 Bus、不占线程。
///
/// 不是 Module。`Application::spin()` 不开线程。`spin_once()` 调 `run()`。
/// 持续跑须由带 `enable_thread` 的 Module 在 `run()` 里调用本对象的 `run()`。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Ports InPort / OutPort / Depends 列表
template <typename Parent, typename... Ports>
class Router : public Plugin<
                 Parent,
                 layer::Router,
                 typename assembly_detail::ModulePorts<Ports...>::Port>,
               public assembly_detail::ModuleAccess<Ports...>
{
  static_assert(assembly_detail::ModulePorts<Ports...>::check_ports(), "Router 契约不满足");

  using Base = Plugin<
    Parent,
    layer::Router,
    typename assembly_detail::ModulePorts<Ports...>::Port>;

 public:
  using Port = typename assembly_detail::ModulePorts<Ports...>::Port;
  using PortsTuple = typename Port::PortsTuple;
  using Port::consume;
  using Port::consume_handle;
  using Port::deliver;
  using Port::get;
  using Port::handle;
  using Port::has_subscriber;
  using Port::peek;
  using Port::peek_handle;
  using Port::send;
  using Port::take;

  /// @param parent 直接上层
  explicit Router(Parent & parent) : Base(parent)
  {
    this->Port::install_ports(this->highest());
  }
  Router(const Router &) = delete;
  Router & operator=(const Router &) = delete;

  /// 一拍：只调 `run()`。
  void spin_once() override
  {
    this->ensure_inited();
    this->run();
  }

 protected:
  void collect_ports(std::vector<plugin_detail::PortInfo> & out) const override
  {
    Port::collect_ports(out);
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_ROUTER_HPP
