#ifndef TACT_MEMORY_GLOBAL_MEMORY_HPP
#define TACT_MEMORY_GLOBAL_MEMORY_HPP

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

#include "tact/core/data/reader_pins.hpp"
#include "tact/core/memory/bus.hpp"
#include "tact/core/memory/memory_bank.hpp"

namespace tact
{

/// Application Bank 持有的跨模块存储。对用户呈现为 GlobalBus（同一对象）。
///
/// 时间表只属于本类型：容量在构造时固定，运行时不扩容。满则丢掉最旧的一条。
/// put / at 各持一把短锁，拷完句柄即释放，可被多个 Module 线程并发访问。
/// `at` 走精确时间戳匹配；需要时序插值的坐标系变换请使用 `tact::tf`。
///
/// @tparam Type 载荷
/// @tparam Topic 哪一份量
template <typename Type, typename Topic>
class GlobalMemory : public GlobalBus<Type, Topic>
{
 public:
  /// 分配这一份时间表。
  /// @param capacity 条目数；0 视为 1（至少留最新一份）
  explicit GlobalMemory(std::size_t capacity);

  ~GlobalMemory() = default;

  /// 按 t 精确查找；没有该时刻则空。
  ///
  /// @param t 查询时刻
  /// @return 命中的句柄；没有则空
  std::optional<DataHandle<Type>> lookup(Timestamp t) const;

 protected:
  friend class GlobalBus<Type, Topic>;

  struct Sample
  {
    Timestamp t;
    DataHandle<Type> handle;
  };

  mutable std::mutex mu_;
  std::size_t capacity_;
  std::vector<Sample> samples_;
  mutable detail::ReaderPins<Type> readers_;
  Timestamp last_t_{};
  bool has_last_ = false;
};

template <typename Type, typename Topic>
GlobalMemory<Type, Topic>::GlobalMemory(std::size_t capacity)
    : capacity_(capacity == 0 ? 1 : capacity)
{
  samples_.reserve(capacity_);
}

template <typename Type, typename Topic>
std::optional<DataHandle<Type>> GlobalMemory<Type, Topic>::lookup(Timestamp t) const
{
  std::lock_guard<std::mutex> lock(mu_);
  for (const auto & sample : samples_) {
    if (sample.t == t) {
      return sample.handle;
    }
  }
  return std::nullopt;
}

template <typename Type, typename Topic>
void GlobalBus<Type, Topic>::put(Timestamp t, DataHandle<Type> handle)
{
  auto & mem = static_cast<GlobalMemory<Type, Topic> &>(*this);
  if (!handle) {
    return;
  }
  std::lock_guard<std::mutex> lock(mem.mu_);
  if (mem.has_last_ && t < mem.last_t_) {
    return;
  }
  if (mem.has_last_ && t == mem.last_t_ && !mem.samples_.empty()) {
    mem.samples_.back().handle = std::move(handle);
    return;
  }
  if (mem.samples_.size() == mem.capacity_) {
    mem.samples_.erase(mem.samples_.begin());
  }
  mem.samples_.push_back(typename GlobalMemory<Type, Topic>::Sample{t, std::move(handle)});
  mem.last_t_ = t;
  mem.has_last_ = true;
}

template <typename Type, typename Topic>
std::optional<DataHandle<Type>> GlobalBus<Type, Topic>::at(Timestamp t) const
{
  return static_cast<const GlobalMemory<Type, Topic> &>(*this).lookup(t);
}

template <typename Type, typename Topic>
std::optional<DataHandle<Type>> GlobalBus<Type, Topic>::latest_handle() const
{
  const auto & mem = static_cast<const GlobalMemory<Type, Topic> &>(*this);
  std::lock_guard<std::mutex> lock(mem.mu_);
  if (mem.samples_.empty()) {
    return std::nullopt;
  }
  return mem.samples_.back().handle;
}

template <typename Type, typename Topic>
const Type * GlobalBus<Type, Topic>::latest() const
{
  const auto & mem = static_cast<const GlobalMemory<Type, Topic> &>(*this);
  std::lock_guard<std::mutex> lock(mem.mu_);
  if (mem.samples_.empty()) {
    return nullptr;
  }
  return mem.readers_.Pin(mem.samples_.back().handle);
}

/// 给 core 的 `global_memory_impl` 声明补定义。默认时间表容量 16。
template <typename Type, typename Topic>
struct global_memory_impl
{
  using type = GlobalMemory<Type, Topic>;
  static std::unique_ptr<type> make() { return std::make_unique<type>(16); }
};

}  // namespace tact

#endif  // TACT_MEMORY_GLOBAL_MEMORY_HPP
