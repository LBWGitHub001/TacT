#ifndef REFACTOR_FRAMEWORK_PORT_IN_PORT_HPP
#define REFACTOR_FRAMEWORK_PORT_IN_PORT_HPP

#include <cstdint>
#include <stdexcept>

#include "framework/port/iport.hpp"
#include "framework/port/out_port.hpp"
#include "framework/port/port_binding.hpp"

namespace refactor
{

/// 直连输入端。同一 Topic 只能有一个 InPort。构造时自动接到已有 Out 的槽。
///
/// @tparam Type 载荷
/// @tparam Topic 谁连谁
template <typename Type, typename Topic>
class InPort : public IPort<Type, Topic>
{
 public:
  /// 登记为该 Topic 唯一 In。若已有 In 则抛错（多对一不允许）。
  /// @throws std::logic_error Topic 上已有 InPort
  InPort()
  {
    auto & binding = port_binding<Type, Topic>();
    if (binding.in != nullptr) {
      throw std::logic_error("同一 Topic 只能有一个 InPort");
    }
    binding.in = this;
    if (binding.out != nullptr) {
      attach(binding.out);
    }
  }

  InPort(const InPort &) = delete;
  InPort & operator=(const InPort &) = delete;

  ~InPort()
  {
    auto & binding = port_binding<Type, Topic>();
    if (binding.in == this) {
      binding.in = nullptr;
    }
    out_ = nullptr;
  }

  /// 由 OutPort 在配对或注销时调用。用户不要调。
  /// @param out 对端；空指针表示断开
  void attach(OutPort<Type, Topic> * out) { out_ = out; }

  /// @return 当前载荷；尚未到达或未配对为空
  const Type * get() const
  {
    if (out_ == nullptr) {
      return nullptr;
    }
    last_handle_ = out_->handle();
    return last_handle_.get();
  }

  /// @return 对端 generation；未配对为 0
  std::uint64_t generation() const
  {
    if (out_ == nullptr) {
      return 0;
    }
    return out_->generation();
  }

  /// 等到对端 generation > last。未配对则立即返回。
  /// @param last 上次见到的代数
  void wait_until(std::uint64_t last)
  {
    if (out_ == nullptr) {
      return;
    }
    out_->wait_until(last);
  }

  /// 转给对端 OutPort，唤醒 wait_until。不与 Module 的 request_stop 同名。
  void stop_wait()
  {
    if (out_ != nullptr) {
      out_->stop_wait();
    }
  }

 private:
  OutPort<Type, Topic> * out_ = nullptr;
  mutable DataHandle<Type> last_handle_;
};

template <typename Type, typename Topic>
OutPort<Type, Topic>::OutPort()
{
  auto & binding = port_binding<Type, Topic>();
  if (binding.out != nullptr) {
    throw std::logic_error("同一 Topic 只能有一个 OutPort");
  }
  binding.out = this;
  if (binding.in != nullptr) {
    binding.in->attach(this);
  }
}

template <typename Type, typename Topic>
OutPort<Type, Topic>::~OutPort()
{
  auto & binding = port_binding<Type, Topic>();
  if (binding.out == this) {
    if (binding.in != nullptr) {
      binding.in->attach(nullptr);
    }
    binding.out = nullptr;
  }
}

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_IN_PORT_HPP
