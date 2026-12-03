#ifndef REFACTOR_FRAMEWORK_MEMORY_LOCAL_MEMORY_HPP
#define REFACTOR_FRAMEWORK_MEMORY_LOCAL_MEMORY_HPP

#define REFACTOR_FRAMEWORK_MEMORY_SKIP_LOCAL
#include "framework/memory/local_bus.hpp"
#undef REFACTOR_FRAMEWORK_MEMORY_SKIP_LOCAL

#include <utility>

namespace refactor
{

/// Module Bank 持有的模块内当前槽。对用户呈现为 LocalBus（同一对象）。
///
/// 无历史、无时间戳、无锁。用户不写这个类型，由 CreateLocalBus 第一次申请时创建。
///
/// @tparam Type 载荷
/// @tparam Topic 哪一份量
template <typename Type, typename Topic>
class LocalMemory : public LocalBus<Type, Topic>
{
 public:
  LocalMemory() = default;

 private:
  friend class LocalBus<Type, Topic>;

  DataHandle<Type> handle_;
};

template <typename Type, typename Topic>
void LocalBus<Type, Topic>::put(DataHandle<Type> handle)
{
  auto & mem = static_cast<LocalMemory<Type, Topic> &>(*this);
  mem.handle_ = std::move(handle);
}

template <typename Type, typename Topic>
const Type * LocalBus<Type, Topic>::get() const
{
  const auto & mem = static_cast<const LocalMemory<Type, Topic> &>(*this);
  return mem.handle_.get();
}

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_MEMORY_LOCAL_MEMORY_HPP
