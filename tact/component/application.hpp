#ifndef TACT_COMPONENT_APPLICATION_HPP
#define TACT_COMPONENT_APPLICATION_HPP

#include "tact/core/plugin/plugin.hpp"
#include "tact/port/enable_wire.hpp"

namespace tact
{

/// 预设 App 层组件：全局 Memory + GlobalBus + 本实例上的 Port 接线表。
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

  /// 给混了 `enable_thread` 的直接子组件各开一条线程跑 `spin()`，阻塞到
  /// `request_stop` 再 join。接续 Module、Param、Router、Device 不开框架线程。
  void spin() override { this->spin_threaded_children(); }
};

}  // namespace tact

#endif  // TACT_COMPONENT_APPLICATION_HPP
