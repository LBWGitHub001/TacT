#ifndef TACT_PORT_ENABLE_WIRE_HPP
#define TACT_PORT_ENABLE_WIRE_HPP

#include "tact/core/plugin/iplugin.hpp"
#include "tact/port/port_bank.hpp"

namespace tact
{

/// Application 的接线能力。PortBank 挂在本实例上，不是进程级表。
///
/// Module 构造时 `install_ports(highest())` 把端口登记进来；用户不写 `connect()`。
class enable_wire : public wire_capability, public PortBank
{};

}  // namespace tact

#endif  // TACT_PORT_ENABLE_WIRE_HPP
