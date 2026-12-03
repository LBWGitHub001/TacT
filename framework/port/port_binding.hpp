#ifndef REFACTOR_FRAMEWORK_PORT_PORT_BINDING_HPP
#define REFACTOR_FRAMEWORK_PORT_PORT_BINDING_HPP

namespace refactor
{

template <typename Type, typename Topic>
class OutPort;

template <typename Type, typename Topic>
class InPort;

/// 同一 Topic 上至多一个 Out、一个 In 的登记表。用户不要写这个类型。
///
/// 进程内按 Type+Topic 各一份。端口析构会注销，便于测试复用 Topic。
/// 一对多 / 多对一在登记时抛错，不做自动对接。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
struct PortBinding
{
  OutPort<Type, Topic> * out = nullptr;
  InPort<Type, Topic> * in = nullptr;
};

/// @return 该 Type+Topic 的过程内登记表
template <typename Type, typename Topic>
PortBinding<Type, Topic> & port_binding()
{
  static PortBinding<Type, Topic> binding;
  return binding;
}

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_PORT_BINDING_HPP
