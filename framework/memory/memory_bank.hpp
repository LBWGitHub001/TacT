#ifndef REFACTOR_FRAMEWORK_MEMORY_MEMORY_BANK_HPP
#define REFACTOR_FRAMEWORK_MEMORY_MEMORY_BANK_HPP

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <utility>

#include "framework/memory/global_memory.hpp"
#include "framework/memory/local_memory.hpp"

namespace ckyf
{

/// 按 Topic 懒创建、持有若干 Memory。键是 Topic 的 type_index，只在构造期查找。
class MemoryBank
{
 public:
  MemoryBank() = default;
  MemoryBank(const MemoryBank &) = delete;
  MemoryBank & operator=(const MemoryBank &) = delete;

 protected:
  struct Slot
  {
    const std::type_info * type = nullptr;
    const std::type_info * topic = nullptr;
    std::unique_ptr<void, void (*)(void *)> ptr;

    Slot(
      const std::type_info * payload_type,
      const std::type_info * topic_type,
      std::unique_ptr<void, void (*)(void *)> owned)
        : type(payload_type), topic(topic_type), ptr(std::move(owned))
    {}
  };

  /// 取已有槽或新建。
  /// @tparam Mem 要创建的 Memory 类型
  /// @tparam Type 载荷，须与 Mem 一致
  /// @tparam Topic 哪一份量
  /// @param make 第一次申请时才调用的工厂
  /// @return Mem 引用
  /// @throws std::logic_error 同一 Topic 已用另一种 Type
  template <typename Mem, typename Type, typename Topic, typename Factory>
  Mem & ensure(Factory && make)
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
          std::unique_ptr<void, void (*)(void *)>(raw, deleter)});
      return *static_cast<Mem *>(inserted.first->second.ptr.get());
    }
    if (it->second.type == nullptr || *it->second.type != typeid(Type)) {
      throw std::logic_error("同一 Topic 只能对应一种 Type");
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

 private:
  std::unordered_map<std::type_index, Slot> slots_;
};

/// Application 持有。第一次 CreateGlobalBus 时创建 GlobalMemory。
class GlobalMemoryBank : public MemoryBank
{
 public:
  /// 默认时间表容量。用户不再按 Topic 单独配置。
  static constexpr std::size_t kDefaultCapacity = 16;

  /// 按 Type+Topic 取或创建 GlobalMemory。
  /// @return 该 Topic 唯一的 GlobalBus（即 GlobalMemory）
  /// @throws std::logic_error Topic 已绑定另一种 Type
  template <typename Type, typename Topic>
  GlobalMemory<Type, Topic> & memory()
  {
    return ensure<GlobalMemory<Type, Topic>, Type, Topic>(
      [] { return std::make_unique<GlobalMemory<Type, Topic>>(kDefaultCapacity); });
  }
};

/// Module 持有。第一次 CreateLocalBus 时创建 LocalMemory。
class LocalMemoryBank : public MemoryBank
{
 public:
  /// 按 Type+Topic 取或创建 LocalMemory。
  /// @return 该 Topic 唯一的 LocalBus（即 LocalMemory）
  /// @throws std::logic_error Topic 已绑定另一种 Type
  template <typename Type, typename Topic>
  LocalMemory<Type, Topic> & local()
  {
    return ensure<LocalMemory<Type, Topic>, Type, Topic>(
      [] { return std::make_unique<LocalMemory<Type, Topic>>(); });
  }
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_MEMORY_MEMORY_BANK_HPP
