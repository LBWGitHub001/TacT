#ifndef REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

#if defined(__has_include)
#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define CKYF_HAS_CXA_DEMANGLE 1
#endif
#endif

namespace ckyf
{

template <typename Parent, typename Layer, typename... Mixins>
class Plugin;

namespace plugin_detail
{

/// 诊断收集用的一条端口，不是用户 API。
struct PortInfo
{
  bool is_out = false;
  const std::type_info * topic = nullptr;
  const std::type_info * owner = nullptr;
};

/// `struct_info` 用人话（demangle），`struct_symbol` 用 `typeid().name()` 原串。
///
/// @param ti 类型
/// @param readable true 则 demangle
/// @return 展示用名字；demangle 失败则退回原串
inline std::string type_label(const std::type_info & ti, bool readable)
{
  const char * raw = ti.name();
  if (raw == nullptr || raw[0] == '\0') {
    return {};
  }
  if (!readable) {
    return raw;
  }
#if defined(CKYF_HAS_CXA_DEMANGLE)
  int status = 0;
  char * demangled = abi::__cxa_demangle(raw, nullptr, nullptr, &status);
  std::string out = (status == 0 && demangled != nullptr) ? demangled : raw;
  std::free(demangled);
  return out;
#else
  return raw;
#endif
}

#undef CKYF_HAS_CXA_DEMANGLE

}  // namespace plugin_detail

/// 组件：可独立构造、可被上一层包含的装配单位。
///
/// 类型上即本基类（经 Plugin<Parent, Layer, 能力...>）。行为完全由打开的
/// 能力决定；未打开的能力在该类型上不存在。
///
/// 用户只调：`run` / `spin_once` / `spin` / `request_stop` / `struct_info` /
/// `struct_symbol` / `info`，以及 Plugin 上的 `parent()` / `highest()`。
/// 子表、登记、层级标签不是公开接口。
///
/// - 是组件：App、Module、Stage（同一类事物的不同层级）。
/// - 不是组件：Port、Trigger、Memory、Bus、Wire、Highest（能力、实现细节或哨兵）。
/// - 链条：Highest（无实例）→ Application → Module → Stage。
/// - 能力：enable_port / enable_trigger / enable_memory<Global|Local> /
///   enable_bus<Derived, Global|Local> / enable_wire。能力函数只在对应
///   enable_* 上。
/// - Memory 是 enable_memory 产生的功能，不是第四层组件。
///
/// 子组件在 Plugin 构造时登记到父的 `children_`，C++17 不能反射成员。
/// Port / Memory / Trigger 热路径（send / get / at）仍无虚函数。本类型的虚函数
/// 只用于装配、生命周期与诊断。
///
/// 判定：能作为另一组件的成员被持有，并能按能力被 Create*Bus / send / run
/// 使用的是组件；只按 Topic 存一份数据的槽不是。
class IPlugin
{
  template <typename Parent, typename Layer, typename... Mixins>
  friend class Plugin;

 public:
  IPlugin(const IPlugin &) = delete;
  IPlugin & operator=(const IPlugin &) = delete;

  /// 多态析构。子组件必须先于父销毁并从 `children_` 摘掉。
  virtual ~IPlugin() = default;

  /// 一拍计算。默认空。用户 Module::run() 覆盖本函数。
  ///
  /// 不是生命周期：不递归子组件、不开线程。热路径上 TaskLoop 仍直接调具体类型的
  /// `run()`，不必走虚表。
  virtual void run() {}

  /// 按登记顺序对每个子组件 `spin_once()`。Application 用这个跑整棵 Module 树一拍。
  /// Module 覆盖为只调 `run()`，不自动跑 Stage。
  virtual void spin_once()
  {
    for (IPlugin * child : children_) {
      child->spin_once();
    }
  }

  /// 持续运行直到 `request_stop`。默认空（Stage）。Application / Module 覆盖。
  virtual void spin() {}

  /// 置停本节点并递归子组件，叫醒 `spin()` 的等待。
  virtual void request_stop()
  {
    stop_.store(true);
    cv_.notify_all();
    for (IPlugin * child : children_) {
      child->request_stop();
    }
  }

  /// 组级树 +（仅链顶）数据流，类型名 demangle，方便人读。
  ///
  /// @return 多行文本，如 `port_line::GenerateModule`
  std::string struct_info() const { return format_structure(true); }

  /// 组级树 +（仅链顶）数据流，类型名用 `typeid().name()` 原串。
  ///
  /// @return 多行文本，如 `N9port_line14GenerateModuleE`
  std::string struct_symbol() const { return format_structure(false); }

  /// 同 `struct_info()`。给人看的默认入口。
  ///
  /// @return 多行文本
  virtual std::string info() const { return struct_info(); }

 protected:
  IPlugin() = default;

  /// Application::spin 是否为本组件开线程。Continuation 为 false。
  ///
  /// 派生类不能经 `IPlugin*` 调另一实例的 protected 虚函数，开线程循环放在
  /// `spin_threaded_children()` 里，由本类直接读 `children_`。
  ///
  /// @return 默认 false（App / Stage）；Module 覆盖
  virtual bool owns_thread() const { return false; }

  /// 层级标签，供 `info()` 打印。Plugin 按 Layer 覆盖。
  virtual const char * layer_name() const { return "Plugin"; }

  /// Trigger 名。仅 Module 覆盖；其它层为空串。
  virtual const char * trigger_name() const { return ""; }

  /// 把本组件的 In/Out Topic 追加到 `out`。默认没有端口。
  virtual void collect_ports(std::vector<plugin_detail::PortInfo> & out) const
  {
    (void)out;
  }

  /// @return 是否已 request_stop（IPlugin 自己的停机旗，不是 Trigger 的 stop_）
  bool stopping() const { return stop_.load(); }

  /// Application::spin 阻塞到 `request_stop`。
  void wait_until_stop()
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [this] { return stop_.load(); });
  }

  /// 给 `owns_thread()` 的直接子组件各开一条线程跑 `spin()`，阻塞到本节点
  /// `request_stop` 再递归停子树并 join。
  void spin_threaded_children()
  {
    std::vector<std::thread> threads;
    for (IPlugin * child : children_) {
      if (child->owns_thread()) {
        threads.emplace_back([child] { child->spin(); });
      }
    }
    wait_until_stop();
    for (IPlugin * child : children_) {
      child->request_stop();
    }
    for (std::thread & th : threads) {
      th.join();
    }
  }

  /// 把本节点及子树写成缩进文本。
  ///
  /// @param text 追加目标
  /// @param indent 层数，每层两个空格
  /// @param readable true 则类型名 demangle
  void append_tree(std::string & text, int indent, bool readable) const
  {
    text.append(static_cast<std::size_t>(indent) * 2, ' ');
    text += layer_name();
    text += ' ';
    text += plugin_detail::type_label(typeid(*this), readable);
    if (trigger_name()[0] != '\0') {
      text += " [";
      text += trigger_name();
      text += ']';
    }
    text += '\n';
    std::vector<plugin_detail::PortInfo> ports;
    collect_ports(ports);
    for (const plugin_detail::PortInfo & p : ports) {
      text.append(static_cast<std::size_t>(indent + 1) * 2, ' ');
      text += p.is_out ? "Out " : "In ";
      text += p.topic != nullptr ? plugin_detail::type_label(*p.topic, readable) : "?";
      text += '\n';
    }
    for (const IPlugin * child : children_) {
      child->append_tree(text, indent + 1, readable);
    }
  }

  /// 收集子树端口，按 Topic 把唯一 Out 与唯一 In 写成一行。
  ///
  /// @param text 追加目标
  /// @param readable true 则类型名 demangle
  void append_dataflow(std::string & text, bool readable) const
  {
    std::vector<plugin_detail::PortInfo> ports;
    gather_ports(ports);
    struct Edge
    {
      const std::type_info * topic = nullptr;
      const std::type_info * out_owner = nullptr;
      const std::type_info * in_owner = nullptr;
    };
    std::unordered_map<std::string, Edge> edges;
    for (const plugin_detail::PortInfo & p : ports) {
      if (p.topic == nullptr) {
        continue;
      }
      Edge & edge = edges[p.topic->name()];
      edge.topic = p.topic;
      if (p.is_out) {
        edge.out_owner = p.owner;
      } else {
        edge.in_owner = p.owner;
      }
    }
    const auto label = [readable](const std::type_info * ti) {
      return ti != nullptr ? plugin_detail::type_label(*ti, readable)
                           : std::string{"?"};
    };
    for (const auto & kv : edges) {
      text += "  ";
      text += label(kv.second.topic);
      text += ": ";
      text += label(kv.second.out_owner);
      text += " -> ";
      text += label(kv.second.in_owner);
      text += '\n';
    }
  }

  void gather_ports(std::vector<plugin_detail::PortInfo> & ports) const
  {
    const std::size_t begin = ports.size();
    collect_ports(ports);
    const std::type_info * owner = &typeid(*this);
    for (std::size_t i = begin; i < ports.size(); ++i) {
      ports[i].owner = owner;
    }
    for (const IPlugin * child : children_) {
      child->gather_ports(ports);
    }
  }

  /// @param readable true 则 demangle
  /// @return 树 + 链顶数据流
  std::string format_structure(bool readable) const
  {
    std::string text;
    append_tree(text, 0, readable);
    if (parent_plugin_ == nullptr) {
      text += "Dataflow:\n";
      append_dataflow(text, readable);
    }
    return text;
  }

 private:
  /// 把子组件挂到本节点。Plugin 构造时调用。
  ///
  /// @param child 直接下层组件
  void add_child(IPlugin & child)
  {
    child.parent_plugin_ = this;
    children_.push_back(&child);
  }

  /// 子组件析构时从本节点摘掉，避免父还握着悬空指针。
  ///
  /// @param child 正在销毁的下层
  void remove_child(IPlugin & child)
  {
    children_.erase(
      std::remove(children_.begin(), children_.end(), &child), children_.end());
    if (child.parent_plugin_ == this) {
      child.parent_plugin_ = nullptr;
    }
  }

  IPlugin * parent_plugin_ = nullptr;
  std::vector<IPlugin *> children_;
  std::atomic<bool> stop_{false};
  std::mutex mu_;
  std::condition_variable cv_;
};

}  // namespace ckyf

#endif  // REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP
