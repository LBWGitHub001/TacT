#ifndef TACT_PORT_PORT_BANK_HPP
#define TACT_PORT_PORT_BANK_HPP

#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

#include "tact/core/data/topic.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/diag/policy.hpp"

namespace tact
{

template <typename Type, typename Topic>
class TypedOutPort;

template <typename Type, typename Topic>
class TypedInPort;

template <typename Type, typename Topic>
class TypedResponsePort;

template <typename Type, typename Topic>
class TypedRequestPort;

/// 挂在 Application 实例上的接线表。按 Topic 把唯一出端与唯一入端配成 Wire。
///
/// 流水线：OutPort ↔ InPort。可靠：ResponsePort ↔ RequestPort。同一 Topic 不能混种。
///
/// 不是用户 API，也不是进程级单例：每个 Application 一份，热路径不查这张表。
class PortBank
{
  template <typename Type, typename Topic>
  friend class TypedOutPort;
  template <typename Type, typename Topic>
  friend class TypedInPort;
  template <typename Type, typename Topic>
  friend class TypedResponsePort;
  template <typename Type, typename Topic>
  friend class TypedRequestPort;

 public:
  PortBank(const PortBank &) = delete;
  PortBank & operator=(const PortBank &) = delete;

 protected:
  PortBank() = default;

  /// 在组件构造完成后检查接线，避免缺少对端的模块进入阻塞等待。
  /// - 缺少输出端：硬错误 `[TACT-E1001]`
  /// - `StrictOutPort` / `ResponsePort` 缺少输入端：硬错误 `[TACT-E1002]`
  /// - 普通流式 `OutPort` 缺少输入端：按策略发出 `[TACT-W1011]`
  void validate_wires(const diag::Policy & policy) const
  {
    for (const auto & [topic, slot] : slots_) {
      const char * label = slot.topic_label.empty() ? topic.name() : slot.topic_label.c_str();
      if (slot.out == nullptr) {
        diag::fail(diag::E1001, "输入缺少输出端", label);
      }
      if (slot.in == nullptr) {
        if (slot.strict_out) {
          diag::fail(diag::E1002, "输出缺少输入端", label);
        } else {
          diag::warn(policy, diag::W1011, "普通输出端口缺少输入端", label);
        }
      }
    }
  }

  void validate_wires() const { validate_wires(diag::Policy{}); }

 private:
  enum class Kind : unsigned char
  {
    None,
    Stream,
    Reliable
  };

  template <typename Type, typename Topic>
  void register_out(TypedOutPort<Type, Topic> & out, bool strict = false)
  {
    register_out_impl<Type, Topic, Kind::Stream, TypedInPort<Type, Topic>>(
      out, diag::format(diag::E1003, "同一 Topic 有多个输出"), strict);
  }

  template <typename Type, typename Topic>
  void register_out(TypedResponsePort<Type, Topic> & out)
  {
    register_out_impl<Type, Topic, Kind::Reliable, TypedRequestPort<Type, Topic>>(
      out, diag::format(diag::E1003, "同一 Topic 有多个输出"), true);
  }

  template <typename Type, typename Topic>
  void register_in(TypedInPort<Type, Topic> & in)
  {
    register_in_impl<Type, Topic, Kind::Stream, TypedOutPort<Type, Topic>>(
      in, diag::format(diag::E1004, "同一 Topic 有多个输入"));
  }

  template <typename Type, typename Topic>
  void register_in(TypedRequestPort<Type, Topic> & in)
  {
    register_in_impl<Type, Topic, Kind::Reliable, TypedResponsePort<Type, Topic>>(
      in, diag::format(diag::E1004, "同一 Topic 有多个输入"));
  }

  template <typename Type, typename Topic>
  void unregister_out(TypedOutPort<Type, Topic> & out)
  {
    unregister_out_impl<Type, Topic, TypedInPort<Type, Topic>>(out);
  }

  template <typename Type, typename Topic>
  void unregister_out(TypedResponsePort<Type, Topic> & out)
  {
    unregister_out_impl<Type, Topic, TypedRequestPort<Type, Topic>>(out);
  }

  template <typename Type, typename Topic>
  void unregister_in(TypedInPort<Type, Topic> & in)
  {
    unregister_in_impl<TypedOutPort<Type, Topic>>(in);
  }

  template <typename Type, typename Topic>
  void unregister_in(TypedRequestPort<Type, Topic> & in)
  {
    unregister_in_impl<TypedResponsePort<Type, Topic>>(in);
  }

  struct Slot
  {
    std::type_index payload;
    Kind kind = Kind::None;
    bool strict_out = false;
    std::string topic_label;
    void * out = nullptr;
    void * in = nullptr;

    explicit Slot(std::type_index payload_type, std::string label = {})
        : payload(payload_type), topic_label(std::move(label))
    {}
  };

  template <typename Type, typename Topic>
  Slot & slot_for()
  {
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end()) {
      it = slots_.emplace(
             key, Slot{std::type_index(typeid(Type)), tact::topic_label<Topic>()})
             .first;
      return it->second;
    }
    if (it->second.payload != std::type_index(typeid(Type))) {
      diag::fail(diag::E1005, "两端载荷类型不同");
    }
    return it->second;
  }

  void ensure_kind(Slot & slot, Kind kind)
  {
    if (slot.kind == Kind::None) {
      slot.kind = kind;
      return;
    }
    if (slot.kind != kind) {
      diag::fail(diag::E1006, "普通端口与可靠端口混接");
    }
  }

  template <typename Type, typename Topic, Kind K, typename InT, typename OutT>
  void register_out_impl(OutT & out, std::string dup, bool strict)
  {
    Slot & slot = slot_for<Type, Topic>();
    ensure_kind(slot, K);
    if (slot.out != nullptr && slot.out != &out) {
      throw std::logic_error(std::move(dup));
    }
    slot.out = &out;
    slot.strict_out = strict;
    out.set_connected(slot.in != nullptr);
    if (slot.in != nullptr) {
      static_cast<InT *>(slot.in)->attach(&out);
    }
  }

  template <typename Type, typename Topic, Kind K, typename OutT, typename InT>
  void register_in_impl(InT & in, std::string dup)
  {
    Slot & slot = slot_for<Type, Topic>();
    ensure_kind(slot, K);
    if (slot.in != nullptr && slot.in != &in) {
      throw std::logic_error(std::move(dup));
    }
    slot.in = &in;
    if (slot.out != nullptr) {
      auto * out = static_cast<OutT *>(slot.out);
      out->set_connected(true);
      in.attach(out);
    }
  }

  template <typename Type, typename Topic, typename InT, typename OutT>
  void unregister_out_impl(OutT & out)
  {
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end() || it->second.out != &out) {
      return;
    }
    if (it->second.in != nullptr) {
      static_cast<InT *>(it->second.in)->attach(nullptr);
    }
    it->second.out = nullptr;
    it->second.strict_out = false;
    if (it->second.in == nullptr) {
      slots_.erase(it);
    }
  }

  template <typename OutT, typename InT>
  void unregister_in_impl(InT & in)
  {
    using Topic = typename InT::TopicTag;
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end() || it->second.in != &in) {
      return;
    }
    if (it->second.out != nullptr) {
      static_cast<OutT *>(it->second.out)->set_connected(false);
    }
    it->second.in = nullptr;
    if (it->second.out == nullptr) {
      slots_.erase(it);
    }
  }

  std::unordered_map<std::type_index, Slot> slots_;
};

}  // namespace tact

#endif  // TACT_PORT_PORT_BANK_HPP
