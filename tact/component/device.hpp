#ifndef TACT_COMPONENT_DEVICE_HPP
#define TACT_COMPONENT_DEVICE_HPP

#include <vector>

#include "tact/core/check/check_module.hpp"
#include "tact/core/plugin/enable_port.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/port/ports.hpp"

namespace tact
{

/// 自持线程源头。有 Port，无 Trigger、无 Bus、无 `enable_thread`。
///
/// 不是 Module。`Application::spin()` 不开框架线程。`spin_once()` 保持默认空，
/// 不冒充 SDK 线程。内部线程里 `this->Port::send<Topic>()`；覆盖
/// `request_stop` 时先 `IPlugin::request_stop()`，再停设备并 join。
/// 下游用 Module + `InputTrigger` 换手。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Ports InPort / OutPort 列表，至少一路
template <typename Parent, typename... Ports>
class Device : public Plugin<Parent, layer::Device, enable_port<Ports...>>
{
  static_assert(sizeof...(Ports) >= 1, "Device 至少一路 Port");
  static_assert((check_detail::is_port_v<Ports> && ... && true), "Ports 必须是端口类型");
  static_assert(check_detail::ports_unique<Ports...>(), "同一组件内 Topic 不能重复");

  using Base = Plugin<Parent, layer::Device, enable_port<Ports...>>;

 public:
  using Port = enable_port<Ports...>;
  using PortsTuple = typename Port::PortsTuple;

  /// @param parent 直接上层
  explicit Device(Parent & parent) : Base(parent)
  {
    this->Port::install_ports(this->highest());
  }
  Device(const Device &) = delete;
  Device & operator=(const Device &) = delete;

 protected:
  void collect_ports(std::vector<plugin_detail::PortInfo> & out) const override
  {
    Port::collect_ports(out);
  }
};

}  // namespace tact

#endif  // TACT_COMPONENT_DEVICE_HPP
