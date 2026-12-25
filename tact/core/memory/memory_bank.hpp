#ifndef TACT_CORE_MEMORY_MEMORY_BANK_HPP
#define TACT_CORE_MEMORY_MEMORY_BANK_HPP

#include <memory>
#include <stdexcept>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <utility>

#include "tact/core/diag/format.hpp"
#include "tact/core/memory/bus.hpp"
#include "tact/core/memory/local_bus.hpp"

namespace tact
{

/// 默认 GlobalMemory 实现。core 只声明，tact/memory 补定义。
template <typename Type, typename Topic>
struct global_memory_impl;

/// 默认 LocalMemory 实现。core 只声明，tact/memory 补定义。
template <typename Type, typename Topic>
struct local_memory_impl;

namespace memory_bank_detail
{

template <typename Impl, typename = void>
struct has_memory_type : std::false_type
{};

template <typename Impl>
struct has_memory_type<Impl, std::void_t<typename Impl::type>> : std::true_type
{};

}  // namespace memory_bank_detail


struct MemorySlotMeta
{
  bool is_transform = false;
  bool is_static = false;
  std::size_t capacity = 0;
};

/// 按 Topic 懒创建、持有若干 Memory。键是 Topic 的 type_index，只在构造期查找。
class MemoryBank
{
 public:
  using SlotMeta = MemorySlotMeta;

  MemoryBank() = default;
  MemoryBank(const MemoryBank &) = delete;
  MemoryBank & operator=(const MemoryBank &) = delete;

 protected:
  struct Slot
  {
    const std::type_info * type = nullptr;
    const std::type_info * topic = nullptr;
    const std::type_info * mem_type = nullptr;
    std::unique_ptr<void, void (*)(void *)> ptr;
    SlotMeta meta{};

    Slot(
      const std::type_info * payload_type,
      const std::type_info * topic_type,
      const std::type_info * memory_type,
      std::unique_ptr<void, void (*)(void *)> owned,
      SlotMeta slot_meta = {})
        : type(payload_type),
          topic(topic_type),
          mem_type(memory_type),
          ptr(std::move(owned)),
          meta(slot_meta)
    {}
  };

  /// 取已有槽或新建。
  /// @tparam Mem 要创建的 Memory 类型
  /// @tparam Type 载荷，须与 Mem 一致
  /// @tparam Topic 哪一份量
  /// @param make 第一次申请时才调用的工厂
  /// @return Mem 引用
  /// @throws std::logic_error 同一 Topic 已用另一种 Type 或不同 Memory 实现类型
  template <typename Mem, typename Type, typename Topic, typename Factory>
  Mem & ensure(Factory && make, SlotMeta meta = {})
  {
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end()) {
      std::unique_ptr<Mem> owned = make();
      Mem * raw = owned.release();
      auto deleter = [](void * p) { delete static_cast<Mem *>(p); };
      auto inserted = slots_.emplace(
        key,
        Slot{
          &typeid(Type),
          &typeid(Topic),
          &typeid(Mem),
          std::unique_ptr<void, void (*)(void *)>(raw, deleter),
          meta});
      return *static_cast<Mem *>(inserted.first->second.ptr.get());
    }
    if (it->second.type == nullptr || *it->second.type != typeid(Type) ||
        it->second.mem_type == nullptr || *it->second.mem_type != typeid(Mem)) {
      diag::fail(diag::E4001, "约定为同一资源的同名槽声明了不同类型");
    }
    return *static_cast<Mem *>(it->second.ptr.get());
  }

 public:
  /// 诊断遍历已创建的槽。不是用户 API，热路径不要调。
  ///
  /// @tparam Fn 接受 `(const type_info & type, const type_info & topic)`
  /// @param fn 每个槽回调一次
  template <typename Fn>
  void each_slot(Fn && fn) const
  {
    for (const auto & kv : slots_) {
      if (kv.second.type == nullptr || kv.second.topic == nullptr) {
        continue;
      }
      fn(*kv.second.type, *kv.second.topic);
    }
  }

  /// 诊断遍历已创建的槽及其元数据。
  template <typename Fn>
  void each_slot_meta(Fn && fn) const
  {
    for (const auto & kv : slots_) {
      if (kv.second.type == nullptr || kv.second.topic == nullptr) {
        continue;
      }
      fn(*kv.second.type, *kv.second.topic, kv.second.meta);
    }
  }

 private:
  std::unordered_map<std::type_index, Slot> slots_;
};

/// Application 持有。第一次 CreateGlobalBus 时创建默认 GlobalMemory。
class GlobalMemoryBank : public MemoryBank
{
 public:
  /// 按 Type+Topic 取或创建默认 GlobalMemory。
  /// @return 该 Topic 唯一的 GlobalBus（即 GlobalMemory）
  /// @throws std::logic_error Topic 已绑定另一种 Type
  template <typename Type, typename Topic>
  GlobalBus<Type, Topic> & memory()
  {
    static_assert(
      memory_bank_detail::has_memory_type<global_memory_impl<Type, Topic>>::value,
      "缺 Memory 实现：请 include tact/memory/memory.hpp");
    if constexpr (memory_bank_detail::has_memory_type<global_memory_impl<Type, Topic>>::value) {
      using Mem = typename global_memory_impl<Type, Topic>::type;
      return ensure<Mem, Type, Topic>([] { return global_memory_impl<Type, Topic>::make(); });
    } else {
      return *static_cast<GlobalBus<Type, Topic> *>(nullptr);
    }
  }

  /// 按自定义 Memory 类型取或创建槽位（供 `tact::tf` 等专用总线直接挂载，不经过 `GlobalBus`）。
  template <typename Mem, typename Type, typename Topic, typename Factory>
  Mem & ensure_custom(Factory && make, SlotMeta meta = {})
  {
    return ensure<Mem, Type, Topic>(std::forward<Factory>(make), meta);
  }
};

/// Module 持有。第一次 CreateLocalBus 时创建默认 LocalMemory。
class LocalMemoryBank : public MemoryBank
{
 public:
  /// 按 Type+Topic 取或创建默认 LocalMemory。
  /// @return 该 Topic 唯一的 LocalBus（即 LocalMemory）
  /// @throws std::logic_error Topic 已绑定另一种 Type
  template <typename Type, typename Topic>
  LocalBus<Type, Topic> & local()
  {
    static_assert(
      memory_bank_detail::has_memory_type<local_memory_impl<Type, Topic>>::value,
      "缺 Memory 实现：请 include tact/memory/memory.hpp");
    if constexpr (memory_bank_detail::has_memory_type<local_memory_impl<Type, Topic>>::value) {
      using Mem = typename local_memory_impl<Type, Topic>::type;
      return ensure<Mem, Type, Topic>([] { return local_memory_impl<Type, Topic>::make(); });
    } else {
      return *static_cast<LocalBus<Type, Topic> *>(nullptr);
    }
  }
};

}  // namespace tact

#endif  // TACT_CORE_MEMORY_MEMORY_BANK_HPP
