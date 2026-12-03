#ifndef REFACTOR_FRAMEWORK_MEMORY_IMEMORY_HPP
#define REFACTOR_FRAMEWORK_MEMORY_IMEMORY_HPP

namespace refactor
{

/// 存储设计基类。热路径无虚函数。用户在 Module 上不写这个类型。
///
/// @tparam Type 载荷
/// @tparam Topic 哪一份量
template <typename Type, typename Topic>
class IMemory
{
 public:
  using Payload = Type;
  using TopicTag = Topic;

 protected:
  IMemory() = default;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_MEMORY_IMEMORY_HPP
