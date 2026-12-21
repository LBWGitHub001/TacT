#ifndef TACT_PORT_PORT_BANK_HPP
#define TACT_PORT_PORT_BANK_HPP

#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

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
  /// @throws std::logic_error 任一已注册 Topic 缺少输入端或输出端
  void validate_wires() const
  {
    for (const auto & [topic, slot] : slots_) {
      if (slot.in == nullptr || slot.out == nullptr) {
        throw std::logic_error(std::string("Topic 缺少对端: ") + topic.name());
      }
    }
  }

 private:
  enum class Kind : unsigned char
  {
    None,
    Stream,
    Reliable
  };

  template <typename Type, typename Topic>
  void register_out(TypedOutPort<Type, Topic> & out)
  {
    register_out_impl<Type, Topic, Kind::Stream, TypedInPort<Type, Topic>>(
      out, "同一 Topic 只能有一个 OutPort");
  }

  template <typename Type, typename Topic>
  void register_out(TypedResponsePort<Type, Topic> & out)
  {
    register_out_impl<Type, Topic, Kind::Reliable, TypedRequestPort<Type, Topic>>(
      out, "同一 Topic 只能有一个 ResponsePort");
  }

  template <typename Type, typename Topic>
  void register_in(TypedInPort<Type, Topic> & in)
  {
    register_in_impl<Type, Topic, Kind::Stream, TypedOutPort<Type, Topic>>(
      in, "同一 Topic 只能有一个 InPort");
  }

  template <typename Type, typename Topic>
  void register_in(TypedRequestPort<Type, Topic> & in)
  {
    register_in_impl<Type, Topic, Kind::Reliable, TypedResponsePort<Type, Topic>>(
      in, "同一 Topic 只能有一个 RequestPort");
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
    unregister_in_impl(in);
  }

  template <typename Type, typename Topic>
  void unregister_in(TypedRequestPort<Type, Topic> & in)
  {
    unregister_in_impl(in);
  }

  struct Slot
  {
    std::type_index payload;
    Kind kind = Kind::None;
    void * out = nullptr;
    void * in = nullptr;

    explicit Slot(std::type_index payload_type) : payload(payload_type) {}
  };

  template <typename Type, typename Topic>
  Slot & slot_for()
  {
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end()) {
      it = slots_.emplace(key, Slot{std::type_index(typeid(Type))}).first;
      return it->second;
    }
    if (it->second.payload != std::type_index(typeid(Type))) {
      throw std::logic_error("同一 Topic 只能对应一种 Type");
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
      throw std::logic_error(
        "同一 Topic 两端必须同种：OutPort 配 InPort，或 ResponsePort 配 RequestPort");
    }
  }

  template <typename Type, typename Topic, Kind K, typename InT, typename OutT>
  void register_out_impl(OutT & out, const char * dup)
  {
    Slot & slot = slot_for<Type, Topic>();
    ensure_kind(slot, K);
    if (slot.out != nullptr && slot.out != &out) {
      throw std::logic_error(dup);
    }
    slot.out = &out;
    if (slot.in != nullptr) {
      static_cast<InT *>(slot.in)->attach(&out);
    }
  }

  template <typename Type, typename Topic, Kind K, typename OutT, typename InT>
  void register_in_impl(InT & in, const char * dup)
  {
    Slot & slot = slot_for<Type, Topic>();
    ensure_kind(slot, K);
    if (slot.in != nullptr && slot.in != &in) {
      throw std::logic_error(dup);
    }
    slot.in = &in;
    if (slot.out != nullptr) {
      in.attach(static_cast<OutT *>(slot.out));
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
    if (it->second.in == nullptr) {
      slots_.erase(it);
    }
  }

  template <typename InT>
  void unregister_in_impl(InT & in)
  {
    using Topic = typename InT::TopicTag;
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end() || it->second.in != &in) {
      return;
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
