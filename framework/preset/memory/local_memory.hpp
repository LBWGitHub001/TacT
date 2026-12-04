#ifndef TACT_PRESET_MEMORY_LOCAL_MEMORY_HPP
#define TACT_PRESET_MEMORY_LOCAL_MEMORY_HPP

#include <memory>
#include <utility>

#include "framework/core/memory/local_bus.hpp"
#include "framework/core/memory/memory_bank.hpp"

namespace tact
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

/// 给 core 的 `local_memory_impl` 声明补定义。
template <typename Type, typename Topic>
struct local_memory_impl
{
  using type = LocalMemory<Type, Topic>;
  static std::unique_ptr<type> make() { return std::make_unique<type>(); }
};

}  // namespace tact

#endif  // TACT_PRESET_MEMORY_LOCAL_MEMORY_HPP
