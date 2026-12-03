#ifndef REFACTOR_FRAMEWORK_MEMORY_PICK_MEMORY_HPP
#define REFACTOR_FRAMEWORK_MEMORY_PICK_MEMORY_HPP

#include <type_traits>
#include <utility>

namespace refactor
{

/// 从若干 Memory/Bus 引用里按 Topic 取出那一份。编译期折叠，热路径无查找。
/// Application 的 `memory<Topic>()` 应转发给本函数，并列出全部 GlobalMemory 成员。
///
/// @tparam Topic 要找的存储标签
/// @param first 第一份存储
/// @param rest 其余存储
/// @return 匹配 Topic 的那一份引用
/// @note 没有匹配时 static_assert（pick_memory 缺 Topic）
template <typename Topic, typename First, typename... Rest>
auto & pick_memory(First & first, Rest &... rest)
{
  if constexpr (std::is_same_v<typename std::decay_t<First>::TopicTag, Topic>) {
    return first;
  } else {
    static_assert(sizeof...(Rest) > 0, "pick_memory 缺 Topic");
    return pick_memory<Topic>(rest...);
  }
}

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_MEMORY_PICK_MEMORY_HPP
