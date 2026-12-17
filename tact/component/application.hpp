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

  /// 串行初始化整棵组件树。必须在 `run` / `spin` / `spin_once` 之前调用。
  ///
  /// 覆盖 `IPlugin::init`：本函数走 `init_tree()`，链顶不再虚调自己。
  /// 各子节点的虚 `init()` 才是用户一次性准备。Initial / Process / Device 都会被走到。
  /// @throws std::logic_error 已注册的 Topic 缺少对端
  void init() override
  {
    this->validate_wires();
    this->init_tree();
  }

  /// 给混了 `enable_thread` 的直接子组件各开一条线程跑 `spin()`，阻塞到
  /// `request_stop` 再 join。Initial、Router、Device、Process 不开框架线程。
  void spin() override { this->spin_threaded_children(); }
};

}  // namespace tact

#endif  // TACT_COMPONENT_APPLICATION_HPP
