#ifndef TACT_PORT_REQUEST_PORT_HPP
#define TACT_PORT_REQUEST_PORT_HPP

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <stdexcept>

#include "tact/core/check/port_traits.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/reader_pins.hpp"
#include "tact/core/data/topic.hpp"
#include "tact/port/port_bank.hpp"
#include "tact/port/response_port.hpp"

namespace tact
{

template <typename... Ports>
class enable_port;

/// 可靠输入端实现。公共别名是 `RequestPort<Type, "Name">`。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class TypedRequestPort : public IPort<Type, Topic>
{
  friend class PortBank;
  template <typename... Ports>
  friend class enable_port;

 public:
  TypedRequestPort() = default;
  TypedRequestPort(const TypedRequestPort &) = delete;
  TypedRequestPort & operator=(const TypedRequestPort &) = delete;

  ~TypedRequestPort()
  {
    TypedResponsePort<Type, Topic> * out = nullptr;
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

  /// 读当前载荷并 ack，解开对端 `deliver`。
  /// @return 当前载荷；尚未到达或未配对为空
  const Type * take()
  {
    TypedResponsePort<Type, Topic> * out = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      out = out_;
    }
    if (out == nullptr) {
      return nullptr;
    }
    auto sample = out->snapshot();
    if (!sample.handle) {
      return nullptr;
    }
    const Type * value = nullptr;
    {
      std::lock_guard<std::mutex> lock(mu_);
      value = readers_.Pin(std::move(sample.handle));
    }
    out->ack(sample.generation);
    return value;
  }

  std::uint64_t generation() const
  {
    TypedResponsePort<Type, Topic> * out = nullptr;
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
    bank_ = &bank;
  }

  void attach(TypedResponsePort<Type, Topic> * out)
  {
    TypedResponsePort<Type, Topic> * old_out = nullptr;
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
    TypedResponsePort<Type, Topic> * out = nullptr;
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
    TypedResponsePort<Type, Topic> * out = nullptr;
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
    TypedResponsePort<Type, Topic> * out = nullptr;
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
  PortBank * bank_ = nullptr;
  TypedResponsePort<Type, Topic> * out_ = nullptr;
  Doorbell * doorbell_ = nullptr;
  mutable detail::ReaderPins<Type> readers_;
  mutable std::mutex mu_;
  std::condition_variable cv_;
  bool stop_ = false;
};

namespace check_detail
{

template <typename Type, typename Topic>
struct IsInPort<TypedRequestPort<Type, Topic>> : std::true_type
{};

template <typename Type, typename Topic>
struct IsReliablePort<TypedRequestPort<Type, Topic>> : std::true_type
{};

}  // namespace check_detail

template <typename Type, FixedString Name>
using RequestPort = TypedRequestPort<Type, Topic<Name>>;

}  // namespace tact

#endif  // TACT_PORT_REQUEST_PORT_HPP
