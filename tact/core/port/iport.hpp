#ifndef TACT_CORE_PORT_IPORT_HPP
#define TACT_CORE_PORT_IPORT_HPP

namespace tact
{

/// 直连概念。热路径无虚函数。不存历史、不进 Memory。
///
/// 现成实现在 `tact/port/`：流水线 `InPort` / `OutPort`，可靠
/// `RequestPort` / `ResponsePort`。本类型只有 Type 与 Topic。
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

}  // namespace tact

#endif  // TACT_CORE_PORT_IPORT_HPP
