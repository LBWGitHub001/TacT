#ifndef REFACTOR_FRAMEWORK_PORT_PORT_BANK_HPP
#define REFACTOR_FRAMEWORK_PORT_PORT_BANK_HPP

#include <stdexcept>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>

namespace refactor
{

template <typename Type, typename Topic>
class OutPort;

template <typename Type, typename Topic>
class InPort;

/// 挂在 Application 实例上的接线表。按 Topic 把唯一 Out 与唯一 In 配成 Wire。
///
/// 不是用户 API，也不是进程级单例：每个 Application 一份，热路径不查这张表。
/// 登记只发生在 Module 构造（`install_ports`）。析构时按指针注销，便于同一 App
/// 里测完一组 Module 再装下一组。
///
/// 同一 Topic 第二种 Type、第二个 Out、第二个 In 抛 `logic_error`。一对多 /
/// 多对一不做自动对接。
class PortBank
{
  template <typename Type, typename Topic>
  friend class OutPort;
  template <typename Type, typename Topic>
  friend class InPort;

 public:
  PortBank(const PortBank &) = delete;
  PortBank & operator=(const PortBank &) = delete;

 protected:
  PortBank() = default;

 private:
  /// 把 OutPort 登记到本实例。若对端 In 已在，立刻 `attach`。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 谁连谁
  /// @param out 要登记的输出端
  /// @throws std::logic_error Topic 已绑定另一种 Type，或已有另一个 Out
  template <typename Type, typename Topic>
  void register_out(OutPort<Type, Topic> & out)
  {
    Slot & slot = slot_for<Type, Topic>();
    if (slot.out != nullptr && slot.out != &out) {
      throw std::logic_error("同一 Topic 只能有一个 OutPort");
    }
    slot.out = &out;
    if (slot.in != nullptr) {
      static_cast<InPort<Type, Topic> *>(slot.in)->attach(&out);
    }
  }

  /// 把 InPort 登记到本实例。若对端 Out 已在，立刻 `attach`。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 谁连谁
  /// @param in 要登记的输入端
  /// @throws std::logic_error Topic 已绑定另一种 Type，或已有另一个 In
  template <typename Type, typename Topic>
  void register_in(InPort<Type, Topic> & in)
  {
    Slot & slot = slot_for<Type, Topic>();
    if (slot.in != nullptr && slot.in != &in) {
      throw std::logic_error("同一 Topic 只能有一个 InPort");
    }
    slot.in = &in;
    if (slot.out != nullptr) {
      in.attach(static_cast<OutPort<Type, Topic> *>(slot.out));
    }
  }

  /// OutPort 析构时调用。对端 In 仍在则断开 `attach`。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 谁连谁
  /// @param out 正在销毁的输出端
  template <typename Type, typename Topic>
  void unregister_out(OutPort<Type, Topic> & out)
  {
    const std::type_index key{typeid(Topic)};
    auto it = slots_.find(key);
    if (it == slots_.end() || it->second.out != &out) {
      return;
    }
    if (it->second.in != nullptr) {
      static_cast<InPort<Type, Topic> *>(it->second.in)->attach(nullptr);
    }
    it->second.out = nullptr;
    if (it->second.in == nullptr) {
      slots_.erase(it);
    }
  }

  /// InPort 析构时调用。槽里的 In 指针清空；Out 仍可留给下一对。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 谁连谁
  /// @param in 正在销毁的输入端
  template <typename Type, typename Topic>
  void unregister_in(InPort<Type, Topic> & in)
  {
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

 private:
  struct Slot
  {
    std::type_index payload;
    void * out = nullptr;
    void * in = nullptr;

    explicit Slot(std::type_index payload_type) : payload(payload_type) {}
  };

  /// 取已有槽或新建。Topic 已用另一种 Type 则拒绝。
  ///
  /// @tparam Type 载荷
  /// @tparam Topic 谁连谁
  /// @return 本 Topic 的槽
  /// @throws std::logic_error 同一 Topic 已绑定另一种 Type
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

  std::unordered_map<std::type_index, Slot> slots_;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PORT_PORT_BANK_HPP
