#ifndef TACT_PORT_IN_PORT_HPP
#define TACT_PORT_IN_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <utility>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/reader_pins.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/core/diag/runtime_stats.hpp"
#include "tact/core/diag/policy.hpp"
#include "tact/port/out_port.hpp"
#include "tact/port/port_bank.hpp"

namespace tact
{

template <typename... Ports>
class enable_port;

/// 流水线输入端实现。公共别名是 `InPort<Type, "Name">`。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class TypedInPort : public IPort<Type, Topic>
{
  friend class PortBank;
  template <typename... Ports>
  friend class enable_port;

 public:
  TypedInPort() = default;
  TypedInPort(const TypedInPort &) = delete;
  TypedInPort & operator=(const TypedInPort &) = delete;

  ~TypedInPort()
  {
    TypedOutPort<Type, Topic> * out = nullptr;
    Doorbell * db = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
      db = doorbell_;
      out_ = nullptr;
      doorbell_ = nullptr;
    }
    if (out != nullptr && db != nullptr) {
      out->set_doorbell(nullptr);
    }
    if (bank_ != nullptr) {
      bank_->unregister_in(*this);
      bank_ = nullptr;
    }
  }

  /// @return 当前载荷（粘性读取，保持最新值，不推进 consume 游标）；尚未到达或未配对为空
  /// @note 有效至本线程下一次读取此端口、线程退出或端口销毁。跨线程请传 handle。
  const Type * get() const { return peek(); }

  /// 粘性读取当前最新载荷（保持最新值，不推进 consume 游标）。
  const Type * peek() const
  {
    auto sample = peek_handle();
    std::lock_guard<std::mutex> lock(mu_);
    return readers_.Pin(std::move(sample));
  }

  /// 当前槽的句柄（粘性读取，不推进 consume 游标）。空则尚未到达或未配对。
  /// 转发请 `send(handle)`，不要 `send(*get())`。
  /// @return 共享所有权的句柄
  DataHandle<Type> handle() const { return peek_handle(); }

  /// 粘性读取当前槽的句柄（不推进 consume 游标）。
  DataHandle<Type> peek_handle() const
  {
    TypedOutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
    }
    if (out == nullptr) {
      return {};
    }
#if TACT_RUNTIME_STATS
    // Serialize snapshots so two readers cannot count versions out of order.
    std::unique_lock<std::mutex> stats_lock(mu_);
#endif
    auto sample = out->snapshot();
#if TACT_RUNTIME_STATS
    record_stats_locked(stats_lock, sample.generation);
#endif
    return std::move(sample.handle);
  }

  /// 消费一次当前最新代载荷的句柄：同一 generation 仅返回一次，新帧到达前返回空句柄。
  DataHandle<Type> consume_handle()
  {
    std::unique_lock<std::mutex> lock(mu_);
    TypedOutPort<Type, Topic> * out = out_;
    if (out == nullptr) {
      return {};
    }
    auto sample = out->snapshot();
    if (sample.generation == 0 || sample.generation <= last_taken_) {
      return {};
    }
    last_taken_ = sample.generation;
#if TACT_RUNTIME_STATS
    record_stats_locked(lock, sample.generation);
#endif
    return std::move(sample.handle);
  }

  /// 消费一次当前最新代载荷：同一 generation 仅返回一次，新帧到达前返回 nullptr。
  const Type * consume()
  {
    auto sample = consume_handle();
    if (!sample) {
      return nullptr;
    }
    std::lock_guard<std::mutex> lock(mu_);
    return readers_.Pin(std::move(sample));
  }

#if TACT_RUNTIME_STATS
  const diag::RuntimeStats & stats() const { return stats_; }
#endif

  /// @return 对端 generation；未配对为 0
  std::uint64_t generation() const
  {
    TypedOutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
    }
    if (out == nullptr) {
      return 0;
    }
    return out->generation();
  }

  template <typename Host>
  void bind(Host & host)
  {
    auto & bank = static_cast<PortBank &>(host);
    if (bank_ != nullptr && bank_ != &bank) {
      throw std::logic_error("端口已绑定到其他 Application");
    }
    // 登记可能因 Topic 冲突抛出异常，成功后才能更新析构时使用的指针。
    bank.register_in(*this);
#if TACT_RUNTIME_STATS && !defined(TACT_DIAGNOSTICS_OFF)
    if constexpr (requires { host.diagnostics.max_skip_ratio; }) policy_ = &host.diagnostics;
#endif
    bank_ = &bank;
  }

  void attach(TypedOutPort<Type, Topic> * out)
  {
    TypedOutPort<Type, Topic> * old_out = nullptr;
    Doorbell * db = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      old_out = out_;
      db = doorbell_;
      out_ = out;
    }
    if (old_out != nullptr && old_out != out && db != nullptr) {
      old_out->set_doorbell(nullptr);
    }
    if (out != nullptr && db != nullptr) {
      out->set_doorbell(db);
    }
    cv_.notify_all();
  }

  void set_doorbell(Doorbell * db)
  {
    TypedOutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      doorbell_ = db;
      out = out_;
    }
    if (out != nullptr) {
      out->set_doorbell(db);
    }
  }

  void wait_until(std::uint64_t last)
  {
    TypedOutPort<Type, Topic> * out = nullptr;
    {
      std::unique_lock<std::mutex> lock(mu_);
      cv_.wait(lock, [&] { return stop_ || out_ != nullptr; });
      if (stop_) {
        return;
      }
      out = out_;
    }
    if (out != nullptr) {
      out->wait_until(last);
    }
  }

  void stop_wait()
  {
    TypedOutPort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_ = true;
      out = out_;
    }
    cv_.notify_all();
    if (out != nullptr) {
      out->stop_wait();
    }
  }

 private:
#if TACT_RUNTIME_STATS
  void record_stats_locked(std::unique_lock<std::mutex> & lock, std::uint64_t generation) const
  {
    stats_.on_consume(last_consumed_, generation);
    if (generation != 0 && generation != last_consumed_) {
      last_consumed_ = generation;
#if !defined(TACT_DIAGNOSTICS_OFF)
      if (policy_ && policy_->max_skip_ratio < 1.0) {
        const auto reads = stats_.consume_count.load();
        const auto skips = stats_.skip_count.load();
        const bool high = reads >= policy_->min_consumes &&
          double(skips) / double(reads + skips) > policy_->max_skip_ratio;
        const bool emit = high && !reported_;
        reported_ = high;
        if (emit) {
          lock.unlock();
          diag::warn(*policy_, diag::W2004, "跳过更新比例超过 max_skip_ratio", topic_label<Topic>());
        }
      }
#else
      (void)lock;
#endif
    }
  }
#endif

  PortBank * bank_ = nullptr;
  TypedOutPort<Type, Topic> * out_ = nullptr;
  Doorbell * doorbell_ = nullptr;
  mutable detail::ReaderPins<Type> readers_;
  mutable std::mutex mu_;
  std::condition_variable cv_;
  bool stop_ = false;
  std::uint64_t last_taken_ = 0;
#if TACT_RUNTIME_STATS
#if !defined(TACT_DIAGNOSTICS_OFF)
  const diag::Policy * policy_ = nullptr;
  mutable bool reported_ = false;
#endif
  mutable diag::RuntimeStats stats_;
  mutable std::uint64_t last_consumed_ = 0;
#endif
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsInPort<TypedInPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsStreamPort<TypedInPort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail

template <typename Type, FixedString Name>
using InPort = TypedInPort<Type, Topic<Name>>;

}  // namespace tact

#endif  // TACT_PORT_IN_PORT_HPP
