#ifndef REFACTOR_FRAMEWORK_PORT_IPORT_HPP
#define REFACTOR_FRAMEWORK_PORT_IPORT_HPP

#include <cstdint>

#include "framework/data/data_handle.hpp"

namespace refactor
{

/// 直连设计基类。热路径无虚函数。不存历史、不进 Memory。
///
/// 槽实际由 OutPort 持有；配对后 InPort 指向同一槽。那条实现边用户看不见。
/// OutPort 的 send / wait_until 用互斥量和条件变量做门铃，get 只拷句柄。
///
/// @tparam Type 线上载荷
/// @tparam Topic 谁连谁（1-1）
template <typename Type, typename Topic>
class IPort
{
 public:
  using Payload = Type;
  using TopicTag = Topic;

 protected:
  IPort() = default;
  IPort(const IPort &) = delete;
  IPort & operator=(const IPort &) = delete;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_IPORT_HPP
