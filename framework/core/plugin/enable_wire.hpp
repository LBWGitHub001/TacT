#ifndef TACT_CORE_PLUGIN_ENABLE_WIRE_HPP
#define TACT_CORE_PLUGIN_ENABLE_WIRE_HPP

#include "framework/core/port/port_bank.hpp"

namespace tact
{

/// Application 的接线能力。PortBank 挂在本实例上，不是进程级表。
///
/// 不是第四层组件，也不是用户写的类型。Module 构造时 `install_ports(highest())`
/// 把端口登记进来；用户不写 `connect()`、不声明 Wire。
class enable_wire : public PortBank
{};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_WIRE_HPP
