#ifndef TACT_TF_TF_MEMORY_HPP
#define TACT_TF_TF_MEMORY_HPP

#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>

#include "tact/core/data/timestamp.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/memory/memory_bank.hpp"
#include "tact/core/plugin/iplugin.hpp"
#include "tact/tf/tf_graph.hpp"
#include "tact/tf/transform.hpp"

namespace tact::tf
{

/// 静态/动态边专用共享内存，独立挂载于 GlobalMemoryBank（不继承 GlobalMemory）。
/// 全程按值读写，热路径零堆分配。
template <typename Edge>
class TransformMemory
{
 public:
  using edge_type = Edge;
  static constexpr bool is_static = Edge::is_static;
  static constexpr std::size_t capacity = Edge::capacity;

  TransformMemory() = default;
  TransformMemory(const TransformMemory &) = delete;
  TransformMemory & operator=(const TransformMemory &) = delete;

  /// 静态边一次性无锁发布（调用方应在 init 阶段写入，禁止重复写入以避免数据竞争）。
  void set(const Transform & tf) requires is_static
  {
    bool expected = false;
    if (!static_write_claimed_.compare_exchange_strong(
          expected, true, std::memory_order_acq_rel)) {
      throw std::logic_error("StaticEdge 只允许写入一次");
    }
    static_value_ = Transform(tf.rotation, tf.translation);
    static_initialized_.store(true, std::memory_order_release);
  }

  /// 动态边写入（O(1) 环形覆盖，零堆分配）。
  /// 若 t < last_t_ 则拒绝乱序旧包并返回 false；若 t == last_t_ 则覆盖最新槽位并返回 true。
  bool put(Timestamp t, const Transform & tf) requires (!is_static)
  {
    const Transform normalized(tf.rotation, tf.translation);
    std::lock_guard<std::mutex> lock(mu_);
    if (count_ > 0 && t < last_t_) {
      return false;
    }
    if (count_ > 0 && t == last_t_) {
      const std::size_t latest_idx = (head_ + capacity - 1) % capacity;
      ring_[latest_idx].value = normalized;
      return true;
    }
    ring_[head_] = StampedSample{t, normalized};
    head_ = (head_ + 1) % capacity;
    if (count_ < capacity) {
      ++count_;
    }
    last_t_ = t;
    return true;
  }

  /// 按时间戳 t 查询变换（严格禁止外推）。
  LookupResult lookup(Timestamp t) const
  {
    if constexpr (is_static) {
      if (!static_initialized_.load(std::memory_order_acquire)) {
        return LookupResult{TfStatus::NotInitialized, Transform::identity()};
      }
      return LookupResult{TfStatus::Ok, static_value_};
    } else {
      StampedSample s0{};
      StampedSample s1{};
      {
        std::lock_guard<std::mutex> lock(mu_);
        if (count_ == 0) {
          return LookupResult{TfStatus::NotInitialized, Transform::identity()};
        }
        const std::size_t oldest_idx = (head_ + capacity - count_) % capacity;
        const std::size_t newest_idx = (head_ + capacity - 1) % capacity;
        const Timestamp oldest_t = ring_[oldest_idx].t;
        const Timestamp newest_t = ring_[newest_idx].t;
        if (t < oldest_t) {
          return LookupResult{TfStatus::TooOld, Transform::identity()};
        }
        if (t > newest_t) {
          return LookupResult{TfStatus::TooNew, Transform::identity()};
        }
        if (count_ == 1 || t == oldest_t) {
          return LookupResult{TfStatus::Ok, ring_[oldest_idx].value};
        }
        if (t == newest_t) {
          return LookupResult{TfStatus::Ok, ring_[newest_idx].value};
        }

        // 在逻辑有序区间 [0, count_) 上二分查找第一个 >= t 的位置
        std::size_t lo = 0;
        std::size_t hi = count_ - 1;
        while (lo < hi) {
          const std::size_t mid = lo + (hi - lo) / 2;
          const std::size_t phys = (oldest_idx + mid) % capacity;
          if (ring_[phys].t < t) {
            lo = mid + 1;
          } else {
            hi = mid;
          }
        }
        const std::size_t hi_phys = (oldest_idx + lo) % capacity;
        if (ring_[hi_phys].t == t) {
          return LookupResult{TfStatus::Ok, ring_[hi_phys].value};
        }
        const std::size_t lo_phys = (oldest_idx + lo - 1) % capacity;
        s0 = ring_[lo_phys];
        s1 = ring_[hi_phys];
      }

      // 锁外执行 lerp + SLERP 插值
      const auto dt_total = s1.t.ns() - s0.t.ns();
      if (dt_total <= 0) {
        return LookupResult{TfStatus::Ok, s0.value};
      }
      const auto dt_part = t.ns() - s0.t.ns();
      const double alpha = static_cast<double>(dt_part) / static_cast<double>(dt_total);
      return LookupResult{TfStatus::Ok, Transform::interpolate(s0.value, s1.value, alpha)};
    }
  }

  /// 按值获取最新一帧变换。
  LookupResult latest() const
  {
    if constexpr (is_static) {
      return lookup(Timestamp{});
    } else {
      std::lock_guard<std::mutex> lock(mu_);
      if (count_ == 0) {
        return LookupResult{TfStatus::NotInitialized, Transform::identity()};
      }
      const std::size_t newest_idx = (head_ + capacity - 1) % capacity;
      return LookupResult{TfStatus::Ok, ring_[newest_idx].value};
    }
  }

 private:
  struct StampedSample
  {
    Timestamp t{};
    Transform value{};
  };

  // 动态边存储
  mutable std::mutex mu_;
  std::array<StampedSample, is_static ? 1 : capacity> ring_{};
  std::size_t head_ = 0;
  std::size_t count_ = 0;
  Timestamp last_t_{};

  // 静态边存储
  Transform static_value_{};
  std::atomic<bool> static_initialized_{false};
  std::atomic<bool> static_write_claimed_{false};
};

/// Transform 总线最小权限句柄集合。
template <typename Edge>
struct TransformBus
{
  class ReadOnly
  {
   public:
    using edge_type = Edge;

    ReadOnly() = default;
    explicit ReadOnly(const TransformMemory<Edge> & mem) : mem_(&mem) {}

    bool bound() const noexcept { return mem_ != nullptr; }

    /// 供 `InitBus` / `initTransform` 从宿主 GlobalMemoryBank 绑定。
    void bind_from(GlobalMemoryBank & bank)
    {
      mem_ = &bank.ensure_custom<TransformMemory<Edge>, Transform, Edge>(
        [] { return std::make_unique<TransformMemory<Edge>>(); },
        MemoryBank::SlotMeta{true, Edge::is_static, Edge::capacity});
    }

    void bind_from(GlobalMemoryBank & bank, IPlugin & client)
    {
      bind_from(bank);
      plugin_detail::note_bus(
        client, plugin_detail::kBusTransform, typeid(Transform), typeid(Edge), true, false);
    }

    LookupResult lookup(Timestamp t) const
    {
      return diag::require_bound(mem_, "TransformBus::ReadOnly 句柄未绑定").lookup(t);
    }

    LookupResult latest() const
    {
      return diag::require_bound(mem_, "TransformBus::ReadOnly 句柄未绑定").latest();
    }

   private:
    const TransformMemory<Edge> * mem_ = nullptr;
  };

  class WriteOnly
  {
   public:
    using edge_type = Edge;

    WriteOnly() = default;
    explicit WriteOnly(TransformMemory<Edge> & mem) : mem_(&mem) {}

    WriteOnly(const WriteOnly &) = delete;
    WriteOnly & operator=(const WriteOnly &) = delete;
    WriteOnly(WriteOnly && other) noexcept : mem_(other.mem_) { other.mem_ = nullptr; }
    WriteOnly & operator=(WriteOnly && other) noexcept
    {
      mem_ = other.mem_;
      other.mem_ = nullptr;
      return *this;
    }

    bool bound() const noexcept { return mem_ != nullptr; }

    /// 供 `InitBus` / `initTransform` 从宿主 GlobalMemoryBank 绑定。
    void bind_from(GlobalMemoryBank & bank)
    {
      mem_ = &bank.ensure_custom<TransformMemory<Edge>, Transform, Edge>(
        [] { return std::make_unique<TransformMemory<Edge>>(); },
        MemoryBank::SlotMeta{true, Edge::is_static, Edge::capacity});
    }

    void bind_from(GlobalMemoryBank & bank, IPlugin & client)
    {
      bind_from(bank);
      plugin_detail::note_bus(
        client, plugin_detail::kBusTransform, typeid(Transform), typeid(Edge), false, true);
    }

    void set(const Transform & tf) requires Edge::is_static
    {
      diag::require_bound(mem_, "TransformBus::WriteOnly 句柄未绑定").set(tf);
    }

    bool put(Timestamp t, const Transform & tf) requires (!Edge::is_static)
    {
      return diag::require_bound(mem_, "TransformBus::WriteOnly 句柄未绑定").put(t, tf);
    }

   private:
    TransformMemory<Edge> * mem_ = nullptr;
  };
};

/// 从 GlobalMemoryBank（或继承它的 Application）获取或创建指定边的 TransformMemory。
template <typename Edge>
TransformMemory<Edge> & transform_memory(GlobalMemoryBank & bank)
{
  return bank.ensure_custom<TransformMemory<Edge>, Transform, Edge>(
    [] { return std::make_unique<TransformMemory<Edge>>(); },
    MemoryBank::SlotMeta{true, Edge::is_static, Edge::capacity});
}

/// 获取指定边的只写句柄。
template <typename Edge>
typename TransformBus<Edge>::WriteOnly transform_writer(GlobalMemoryBank & bank)
{
  return typename TransformBus<Edge>::WriteOnly(transform_memory<Edge>(bank));
}

/// 获取指定边的只读句柄。
template <typename Edge>
typename TransformBus<Edge>::ReadOnly transform_reader(GlobalMemoryBank & bank)
{
  return typename TransformBus<Edge>::ReadOnly(transform_memory<Edge>(bank));
}

}  // namespace tact::tf

#endif  // TACT_TF_TF_MEMORY_HPP
