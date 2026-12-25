#ifndef TACT_COMPONENT_DEVICE_HPP
#define TACT_COMPONENT_DEVICE_HPP

#include <vector>

#include "tact/core/check/check_module.hpp"
#include "tact/core/plugin/dependencies.hpp"
#include "tact/core/plugin/enable_bus.hpp"
#include "tact/core/plugin/enable_memory.hpp"
#include "tact/core/plugin/enable_port.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/port/ports.hpp"

namespace tact
{

/// 带 Port、Bus、Memory 的组件。无 Trigger、无 `enable_thread`。
///
/// 与 Module 同一套 Port / Bus / Memory，唯一差别是框架不给它开线程。
/// `Application::spin()` 跳过。`spin_once()` 保持默认空，不冒充设备循环。
/// 设备 SDK 自己的循环里 `this->Port::send<Topic>()`，也可 `Create*Bus`。
/// 覆盖 `request_stop` 时先 `IPlugin::request_stop()`，再停设备并 join。
/// 下游用 Module + `InputTrigger` 换手。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Ports InPort / OutPort / Depends 列表，可为空（只写 Bus 的串口）
template <typename Parent, typename... Ports>
class Device : public Plugin<
                 Parent,
                 layer::Device,
                 typename assembly_detail::ModulePorts<Ports...>::Port,
                 enable_memory<Local>,
                 enable_bus<Device<Parent, Ports...>, Global>,
                 enable_bus<Device<Parent, Ports...>, Local>>,
               public assembly_detail::ModuleAccess<Ports...>,
               public enable_bus_init<Device<Parent, Ports...>>
{
  static_assert(assembly_detail::ModulePorts<Ports...>::check_ports(), "Device 契约不满足");

  using Base = Plugin<
    Parent,
    layer::Device,
    typename assembly_detail::ModulePorts<Ports...>::Port,
    enable_memory<Local>,
    enable_bus<Device<Parent, Ports...>, Global>,
    enable_bus<Device<Parent, Ports...>, Local>>;

 public:
  using Port = typename assembly_detail::ModulePorts<Ports...>::Port;
  using PortsTuple = typename Port::PortsTuple;
  using GlobalAccess = enable_bus<Device<Parent, Ports...>, Global>;
  using LocalAccess = enable_bus<Device<Parent, Ports...>, Local>;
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
  using enable_bus_init<Device<Parent, Ports...>>::InitBus;
  using enable_bus_init<Device<Parent, Ports...>>::initParam;
  using enable_bus_init<Device<Parent, Ports...>>::initTransform;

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
