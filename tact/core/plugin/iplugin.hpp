#ifndef TACT_CORE_PLUGIN_IPLUGIN_HPP
#define TACT_CORE_PLUGIN_IPLUGIN_HPP

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <exception>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

#include "tact/core/diag/policy.hpp"
#include "tact/core/plugin/thread_spec.hpp"

#if defined(__has_include)
#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define TACT_HAS_CXA_DEMANGLE 1
#endif
#endif

namespace tact
{

template <typename Parent, typename Layer, typename... Mixins>
class Plugin;
class IPlugin;

/// 打开了 Port mixin。`struct_for_view` 用 `is_base_of` 探测。
struct port_capability
{};

/// 打开了接线 mixin。现成 `enable_wire` 在 `tact/port/`。
struct wire_capability
{};

/// 打开了 Trigger mixin。`struct_for_view` 用 `is_base_of` 探测。
struct trigger_capability
{};

/// 打开了线程 mixin。`struct_for_view` 用 `is_base_of` 探测。
/// 只有 Module 的线程由框架创建和 join。
struct thread_capability
{};

namespace plugin_detail
{

/// Bus 作用域字面量，供 `note_bus` / JSON `scope` 使用。
inline constexpr const char kBusGlobal[] = "global";
inline constexpr const char kBusLocal[] = "local";
inline constexpr const char kBusTransform[] = "transform";

/// 诊断收集用的一条端口，不是用户 API。
struct PortInfo
{
  bool is_out = false;
  const std::type_info * topic = nullptr;
  const std::type_info * owner = nullptr;
  const IPlugin * node = nullptr;
  bool is_strict = false;
};

/// 某组件调用过的 Create*Bus，不是用户 API。
struct BusUse
{
  const char * scope = "";
  const std::type_info * type = nullptr;
  const std::type_info * topic = nullptr;
  const IPlugin * node = nullptr;
  bool writes = false;  ///< 写入该槽（流向 GSM 的 in）。
  bool reads = false;   ///< 读取该槽（流出 GSM 的 out）。
};

/// 某组件 Bank 里已创建的 Memory 槽，不是用户 API。
struct MemoryInfo
{
  const char * scope = "";
  const std::type_info * type = nullptr;
  const std::type_info * topic = nullptr;
  const IPlugin * host = nullptr;
  bool is_static = false;
  std::size_t capacity = 0;
};

/// 登记 `node` 使用了某 Bus。只应从 `Create*Bus` 调用。
///
/// @param node 调用 Create 的组件
/// @param scope `kBusGlobal` 或 `kBusLocal`
/// @param type 载荷类型
/// @param topic Topic 类型
void note_bus(
  IPlugin & node,
  const char * scope,
  const std::type_info & type,
  const std::type_info & topic,
  bool reads = false,
  bool writes = false);

/// 把 demangle 后的 `Topic<FixedString{...}>` 收成 `Topic<"Name">`。
///
/// GCC 把 NTTP 字符串打成 `(char)码点` 列表。诊断输出要给人看，这里按码点还原。
///
/// @param label demangle 后的类型名
/// @return 能还原时返回 `tact::Topic<"Name">`，否则原样返回
inline std::string pretty_topic_label(std::string label)
{
  const std::string marker = "tact::Topic<tact::FixedString<";
  const auto start = label.find(marker);
  if (start == std::string::npos) {
    return label;
  }
  // Apple Clang：`tact::Topic<tact::FixedString<14ul>{"TrackedTarget"}>`
  const auto brace_quote = label.find("{\"", start);
  if (brace_quote != std::string::npos) {
    const auto quote_end = label.find("\"}", brace_quote + 2);
    if (quote_end != std::string::npos) {
      const std::string name = label.substr(brace_quote + 2, quote_end - brace_quote - 2);
      if (!name.empty()) {
        return label.substr(0, start) + "tact::Topic<\"" + name + "\">";
      }
    }
  }
  const auto chars_at = label.find("{char [", start);
  if (chars_at == std::string::npos) {
    return label;
  }
  std::string name;
  std::size_t i = chars_at;
  while (i < label.size()) {
    const auto code_at = label.find("(char)", i);
    if (code_at == std::string::npos) {
      break;
    }
    i = code_at + 6;
    int code = 0;
    bool any = false;
    while (i < label.size() && label[i] >= '0' && label[i] <= '9') {
      code = code * 10 + (label[i] - '0');
      ++i;
      any = true;
    }
    if (!any) {
      return label;
    }
    if (code != 0) {
      name.push_back(static_cast<char>(code));
    }
  }
  if (name.empty()) {
    return label;
  }
  return label.substr(0, start) + "tact::Topic<\"" + name + "\">";
}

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
#if defined(TACT_HAS_CXA_DEMANGLE)
  int status = 0;
  char * demangled = abi::__cxa_demangle(raw, nullptr, nullptr, &status);
  std::string out = (status == 0 && demangled != nullptr) ? demangled : raw;
  std::free(demangled);
  return pretty_topic_label(std::move(out));
#else
  return raw;
#endif
}

/// JSON 字符串转义，给 `struct_for_view` 用。
///
/// @param s 原文
/// @return 已转义、不含两端引号
inline std::string json_escape(const std::string & s)
{
  std::string out;
  out.reserve(s.size() + 8);
  for (unsigned char c : s) {
    switch (c) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (c < 0x20) {
          break;
        }
        out += static_cast<char>(c);
        break;
    }
  }
  return out;
}

/// @param s 原文
/// @return JSON 字符串字面量
inline std::string json_quote(const std::string & s)
{
  return "\"" + json_escape(s) + "\"";
}

#undef TACT_HAS_CXA_DEMANGLE

}  // namespace plugin_detail

/// 组件：可独立构造、可被上一层包含的装配单位。
///
/// 类型上即本基类（经 Plugin<Parent, Layer, 能力...>）。行为完全由打开的
/// 能力决定；未打开的能力在该类型上不存在。
///
/// 用户只调：`init` / `init_tree` / `run` / `spin_once` / `spin` / `request_stop` /
/// `struct_info` / `struct_symbol` / `struct_for_view`，以及 Plugin 上的
/// `parent()` / `highest()`。`info()` 已弃用。子表、登记、层级标签不是公开接口。
///
/// - 是组件：App、Module、Process、Initial、Router、Device（同一类事物的不同层级）。
/// - 不是组件：Port、Trigger、Memory、Bus、Wire、Highest（能力、实现细节或哨兵）。
/// - 链条：Highest（无实例）→ Application → Module | Device | Router | Initial；Process 只挂 Module。
/// - 能力：enable_port / enable_trigger / enable_thread / enable_memory<Global|Local> /
///   enable_bus<Derived, Global|Local> / enable_wire。能力函数只在对应
///   enable_* 上。只有混了 `enable_thread` 的 Module 可持有内核线程。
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
  friend void plugin_detail::note_bus(
    IPlugin &, const char *, const std::type_info &, const std::type_info &, bool, bool);

 public:
  IPlugin(const IPlugin &) = delete;
  IPlugin & operator=(const IPlugin &) = delete;

  /// 多态析构。子组件必须先于父销毁并从 `children_` 摘掉。
  virtual ~IPlugin() = default;

  /// 本节点一次性准备。默认空。用户在 Initial / Module / Device / Process 覆盖。
  ///
  /// 构造只登记子组件与 `install_ports`。Create*Bus、参数初值、自持线程都写在这里。
  /// 不要在这里调 `run` / `spin`。递归由 `init_tree()` 做，覆盖时不必调基类。
  virtual void init() {}

  /// 可选拓扑绑定钩子：只执行 InitBus / initTransform / initParam 等纯记账操作，不打开硬件。
  /// 由 `Application::init_topology()` 或 `init_tree()` 首次执行前自动调用一次。
  virtual void bind_topology() {}

  /// 递归执行本节点与子树的 `bind_topology()`（每个节点最多执行一次）。
  void bind_topology_tree()
  {
    if (parent_plugin_ != nullptr && !topology_bound_) {
      bind_topology();
      topology_bound_ = true;
    }
    for (IPlugin * child : children_) {
      child->bind_topology_tree();
    }
  }

  /// Project budgets at the root. Individual nodes may suppress a warning locally.
  diag::Policy diagnostics;
  ThreadSpec thread_spec;
  bool external_event_source = false;
  bool startup_unverified() const { return startup_unverified_; }

  /// 串行初始化本节点及子树：先 `init()`，再按登记顺序递归 `children_`。
  ///
  /// 链顶走完后置 `inited_`。公开入口是 `Application::init()`（内部调本函数）。
  /// 未走过链顶则 `run` / `spin` / `spin_once` 抛 `logic_error`。
  void init_tree()
  {
    if (parent_plugin_ == nullptr && inited_.load()) {
      return;
    }
    // 链顶 `Application::init()` 就是本函数的入口，不能再虚调 `init()`，否则递归。
    if (parent_plugin_ != nullptr) {
      if (!topology_bound_) {
        bind_topology();
        topology_bound_ = true;
      }
      init();
    }
    for (IPlugin * child : children_) {
      child->init_tree();
    }
    if (parent_plugin_ == nullptr) {
      validate_startup();
      inited_.store(true);
    }
  }

  /// 链顶尚未 `init_tree` 则抛 `logic_error("必须先 Application::init()")`。
  void ensure_inited() const
  {
    const IPlugin * p = this;
    while (p->parent_plugin_ != nullptr) {
      p = p->parent_plugin_;
    }
    if (!p->inited_.load()) {
      throw std::logic_error("必须先 Application::init()");
    }
  }

  /// 一拍计算。默认空。用户 Module::run() 覆盖本函数。
  ///
  /// 不是生命周期：不递归子组件、不开线程。热路径上 TaskLoop 仍直接调具体类型的
  /// `run()`，不必走虚表。未 `Application::init()` 则抛错。
  virtual void run() { ensure_inited(); }

  /// 按登记顺序对每个子组件 `spin_once()`。Application 用这个跑整棵 Module 树一拍。
  /// Module 覆盖为只调 `run()`，不自动跑 Process。
  virtual void spin_once()
  {
    ensure_inited();
    for (IPlugin * child : children_) {
      child->spin_once();
    }
  }

  /// 持续运行直到 `request_stop`。默认空（Process / Initial）。Application / Module 覆盖。
  virtual void spin() { ensure_inited(); }

  /// 置停本节点并递归子组件，叫醒 `spin()` 的等待。
  virtual void request_stop()
  {
    // 只有首个请求者负责递归停机，防止设备线程被多个调用者同时 join。
    if (stop_.exchange(true)) {
      return;
    }
    for (IPlugin * child : children_) {
      child->request_stop();
    }
    {
      std::lock_guard<std::mutex> lock(mu_);
      stop_complete_ = true;
    }
    cv_.notify_all();
  }

  /// 组级树 +（仅链顶）数据流，类型名 demangle，方便人读。
  ///
  /// @return 多行文本，如 `port_line::GenerateModule`
  std::string struct_info() const { return format_structure(true); }

  /// 组级树 +（仅链顶）数据流，类型名用 `typeid().name()` 原串。
  ///
  /// @return 多行文本，如 `N9port_line14GenerateModuleE`
  std::string struct_symbol() const { return format_structure(false); }

  /// 组件功能 JSON，节点有稳定 `id`，给可视化。
  ///
  /// 字段：`id` / `layer` / `name` / `symbol` / `capabilities` / `trigger` /
  /// `ports` / `buses` / `memories` / `children`。链顶另有 `links`：
  /// `kind=port` 为 1-1 实线，`kind=bus` 为 host 与 clients。
  ///
  /// @return JSON 对象文本
  std::string struct_for_view() const { return format_view(); }

  /// 已弃用，等价于 `struct_info()`。
  ///
  /// @return 多行文本
  [[deprecated("改用 struct_info()、struct_symbol() 或 struct_for_view()")]]
  virtual std::string info() const
  {
    return struct_info();
  }

 protected:
  /// Compare direct children by exact dynamic type and multiplicity, per application.
  template <typename... Components>
  void require_children() const
  {
    std::unordered_map<std::type_index, std::size_t> expected;
    (++expected[typeid(Components)], ...);
    for (const IPlugin * child : children_) {
      auto & remaining = expected[typeid(*child)];
      if (remaining == 0)
        throw std::logic_error("Application 存在未声明或多余的直接组件 " +
                               plugin_detail::type_label(typeid(*child), true));
      --remaining;
    }
    const auto check = [&](const std::type_info & type) {
      if (expected.at(type) != 0)
        throw std::logic_error("Application 缺少直接组件 " + plugin_detail::type_label(type, true) +
                               "，缺少数量 " + std::to_string(expected.at(type)));
    };
    (check(typeid(Components)), ...);
  }

  IPlugin() = default;

  /// Application::spin 是否为本组件开框架线程。由是否混入 `enable_thread` 决定。
  /// Device 的自持线程不走这里。
  ///
  /// 派生类不能经 `IPlugin*` 调另一实例的 protected 虚函数，开线程循环放在
  /// `spin_threaded_children()` 里，由本类直接读 `children_`。
  ///
  /// @return 默认 false；`Plugin` 在带 `thread_capability` 时为 true
  virtual bool owns_thread() const { return false; }

  /// 层级标签，供 `struct_info` / `struct_for_view` 打印。Plugin 按 Layer 覆盖。
  virtual const char * layer_name() const { return "Plugin"; }

  /// 结构图中的专用角色，由组件基类提供，业务派生类沿用。
  /// @return 静态角色名；空指针表示直接使用层级名，不影响调度或能力判断。
  virtual const char * view_role() const { return nullptr; }

  /// 未收到首帧的驱动输入。
  virtual const std::type_info * pending_input() const { return nullptr; }
  virtual void check_budget(const diag::Policy &) const {}

  const diag::Policy & project_policy() const
  {
    return parent_plugin_ ? parent_plugin_->project_policy() : diagnostics;
  }

  void report_warning(const diag::Policy & policy, const char * code, const char * reason) const
  {
    if (!diagnostics.suppress.contains(code))
      diag::warn(policy, code, reason, plugin_detail::type_label(typeid(*this), true));
  }

  // Follow only the input that wakes each module. A seeded input breaks the chain.
  void validate_startup()
  {
    startup_unverified_ = false;
    if (!(diagnostics.max_skip_ratio >= 0 && diagnostics.max_skip_ratio <= 1) ||
        diagnostics.min_consumes == 0 || diagnostics.run_budget.count() < 0 ||
        diagnostics.min_period.count() < 0 || diagnostics.delivery_budget.count() < 0 ||
        diagnostics.shutdown_budget.count() < 0)
      throw std::invalid_argument("无效的 diagnostics 阈值");
    std::vector<plugin_detail::PortInfo> ports;
    gather_ports(ports);
    std::unordered_map<std::string, const IPlugin *> writers;
    for (const auto & p : ports)
      if (p.is_out && p.topic) writers.emplace(p.topic->name(), p.node);

    std::unordered_map<const IPlugin *, bool> done;
    std::size_t threads = 0;
    for (const IPlugin * child : children_) {
      if (child->owns_thread()) ++threads;
      std::vector<const IPlugin *> path;
      const IPlugin * node = child;
      while (node && !node->external_event_source) {
        auto [it, fresh] = done.emplace(node, false);
        if (!fresh) {
          if (!it->second)
            diag::fail(diag::E6001, "等待环没有首个事件，请用 Timer 或在 init 中发送首帧",
                       plugin_detail::type_label(typeid(*node), true));
          break;
        }
        path.push_back(node);
        const auto * topic = node->pending_input();
        if (!topic) break;
        auto writer = writers.find(topic->name());
        node = writer == writers.end() ? nullptr : writer->second;
      }
      if (node && node->external_event_source) startup_unverified_ = true;
      for (auto * item : path) done[item] = true;
    }
#if !defined(TACT_DIAGNOSTICS_OFF)
    if (diagnostics.max_threads && threads > diagnostics.max_threads)
      report_warning(diagnostics, diag::W1006, "工作线程数超过 max_threads");
    for (const auto * child : children_) child->check_budget(diagnostics);
#endif
  }

  virtual const char * trigger_name() const { return ""; }

  /// 把本组件的 In/Out Topic 追加到 `out`。默认没有端口。
  virtual void collect_ports(std::vector<plugin_detail::PortInfo> & out) const
  {
    (void)out;
  }

  /// 本类型打开的 mixin 名。Plugin 按基类填充。
  ///
  /// @param out 追加 `port` / `trigger` / `thread` / `memory.*` / `bus.*` / `wire`
  virtual void collect_capabilities(std::vector<const char *> & out) const
  {
    (void)out;
  }

  /// 本节点 Bank 里已创建的 Memory 槽。Plugin 按 enable_memory 填充。
  ///
  /// @param out 追加目标
  virtual void collect_memories(std::vector<plugin_detail::MemoryInfo> & out) const
  {
    (void)out;
  }

  /// 在初始化写入成功后标记已绑定的全局槽，避免把只读访问误画成写入。
  /// @tparam Type 载荷类型
  /// @tparam Topic 写入的主题
  template <typename Type, typename Topic>
  void mark_global_write()
  {
    for (auto & used : bus_uses_) {
      if (used.scope != nullptr &&
          std::string_view(used.scope) == plugin_detail::kBusGlobal &&
          *used.type == typeid(Type) &&
          *used.topic == typeid(Topic)) {
        used.writes = true;
        return;
      }
    }
  }

  /// 登记本节点调用过 Create*Bus。按 `(scope, topic)` 去重。
  ///
  /// @param scope `kBusGlobal` 或 `kBusLocal`
  /// @param type 载荷
  /// @param topic Topic
  void note_bus(
    const char * scope,
    const std::type_info & type,
    const std::type_info & topic,
    bool reads = false,
    bool writes = false)
  {
    const std::string_view wanted_scope = scope != nullptr ? std::string_view(scope) : std::string_view{};
    for (plugin_detail::BusUse & used : bus_uses_) {
      const std::string_view cur_scope =
        used.scope != nullptr ? std::string_view(used.scope) : std::string_view{};
      if (cur_scope == wanted_scope && used.topic != nullptr && *used.topic == topic) {
        used.reads = used.reads || reads;
        used.writes = used.writes || writes;
        return;
      }
    }
    bus_uses_.push_back({scope, &type, &topic, nullptr, writes, reads});
  }

  /// @return 是否已 request_stop（IPlugin 自己的停机旗，不是 Trigger 的 stop_）
  bool stopping() const { return stop_.load(); }

  /// Application::spin 阻塞到 `request_stop`。
  void wait_until_stop()
  {
    std::unique_lock<std::mutex> lock(mu_);
    cv_.wait(lock, [this] { return stop_complete_; });
  }

  /// 给 `owns_thread()` 的直接子组件各开一条线程跑 `spin()`，阻塞到本节点
  /// 完成子树停机后 join 框架线程。
  void capture_worker_exception(std::exception_ptr error)
  {
    bool first = false;
    {
      std::lock_guard<std::mutex> lock(mu_);
      if (!worker_error_) {
        worker_error_ = std::move(error);
        first = true;
      }
    }
    if (first) {
      request_stop();
    }
  }

  void spin_threaded_children()
  {
    ensure_inited();
    std::vector<std::thread> threads;
    std::size_t finished = 0;
    try {
      for (IPlugin * child : children_) {
        if (!child->owns_thread()) continue;
        threads.emplace_back([child, this, &finished] {
          apply_thread_spec(child->thread_spec);
          try {
            child->spin();
          } catch (...) {
            capture_worker_exception(std::current_exception());
          }
          {
            std::lock_guard<std::mutex> lock(mu_);
            ++finished;
          }
          cv_.notify_all();
        });
      }
    } catch (...) {
      capture_worker_exception(std::current_exception());
    }
    wait_until_stop();
#if !defined(TACT_DIAGNOSTICS_OFF)
    if (diagnostics.shutdown_budget.count() > 0) {
      std::unique_lock<std::mutex> lock(mu_);
      if (!cv_.wait_for(lock, diagnostics.shutdown_budget,
                        [&] { return finished == threads.size(); })) {
        lock.unlock();
        try {
          report_warning(diagnostics, diag::W2009, "停机后仍有工作线程未退出");
        } catch (...) {
          capture_worker_exception(std::current_exception());
        }
      }
    }
#endif
    for (std::thread & th : threads) {
      th.join();
    }
    if (worker_error_) {
      std::rethrow_exception(worker_error_);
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
    for (const plugin_detail::BusUse & bus : bus_uses_) {
      text.append(static_cast<std::size_t>(indent + 1) * 2, ' ');
      text += "Bus ";
      text += bus.scope;
      text += ' ';
      text += bus.topic != nullptr ? plugin_detail::type_label(*bus.topic, readable) : "?";
      text += '\n';
    }
    std::vector<plugin_detail::MemoryInfo> memories;
    collect_memories(memories);
    for (const plugin_detail::MemoryInfo & mem : memories) {
      text.append(static_cast<std::size_t>(indent + 1) * 2, ' ');
      text += "Memory ";
      text += mem.scope;
      text += ' ';
      text += mem.topic != nullptr ? plugin_detail::type_label(*mem.topic, readable) : "?";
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
      ports[i].node = this;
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

  /// 子树里每个节点调用过的 Create*Bus。
  ///
  /// @param out 追加目标
  void gather_buses(std::vector<plugin_detail::BusUse> & out) const
  {
    for (const plugin_detail::BusUse & used : bus_uses_) {
      plugin_detail::BusUse copy = used;
      copy.node = this;
      out.push_back(copy);
    }
    for (const IPlugin * child : children_) {
      child->gather_buses(out);
    }
  }

  /// 子树里每个节点托管的 Memory 槽。
  ///
  /// @param out 追加目标
  void gather_memories(std::vector<plugin_detail::MemoryInfo> & out) const
  {
    collect_memories(out);
    for (const IPlugin * child : children_) {
      child->gather_memories(out);
    }
  }

  /// 把本节点写成 JSON 对象（含 children；链顶再带 links）。
  ///
  /// @param text 追加目标
  /// @param indent 层数
  /// @param id 本节点路径 id，如 `0.1`
  /// @param ids 组件到 id
  /// @param with_links 是否写 `links` 数组
  void append_view_node(
    std::string & text,
    int indent,
    const std::string & id,
    std::unordered_map<const IPlugin *, std::string> & ids,
    bool with_links) const
  {
    ids[this] = id;
    const std::string pad(static_cast<std::size_t>(indent) * 2, ' ');
    const std::string pad1(static_cast<std::size_t>(indent + 1) * 2, ' ');
    const std::string pad2(static_cast<std::size_t>(indent + 2) * 2, ' ');
    text += pad;
    text += "{\n";
    text += pad1;
    text += "\"id\": ";
    text += plugin_detail::json_quote(id);
    text += ",\n";
    text += pad1;
    text += "\"layer\": ";
    text += plugin_detail::json_quote(layer_name());
    text += ",\n";
    if (const char * role = view_role()) {
      text += pad1;
      text += "\"role\": ";
      text += plugin_detail::json_quote(role);
      text += ",\n";
    }
    text += pad1;
    text += "\"name\": ";
    text += plugin_detail::json_quote(plugin_detail::type_label(typeid(*this), true));
    text += ",\n";
    text += pad1;
    text += "\"symbol\": ";
    text += plugin_detail::json_quote(plugin_detail::type_label(typeid(*this), false));
    text += ",\n";
    std::vector<const char *> capabilities;
    collect_capabilities(capabilities);
    append_json_quoted_list(text, pad1, "capabilities", capabilities);
    text += ",\n";
    text += pad1;
    text += "\"trigger\": ";
    text += plugin_detail::json_quote(trigger_name());
    text += ",\n";
    std::vector<plugin_detail::PortInfo> ports;
    collect_ports(ports);
    append_json_ports(text, pad1, pad2, ports);
    text += ",\n";
    append_json_bus_uses(text, pad1, pad2, bus_uses_);
    text += ",\n";
    std::vector<plugin_detail::MemoryInfo> memories;
    collect_memories(memories);
    std::vector<plugin_detail::MemoryInfo> regular_memories;
    for (const auto & m : memories) {
      if (m.scope != nullptr && std::string_view(m.scope) == plugin_detail::kBusTransform) {
        continue;
      }
      regular_memories.push_back(m);
    }
    append_json_memories(text, pad1, pad2, regular_memories);
    text += ",\n";
    text += pad1;
    text += "\"children\": [";
    if (!children_.empty()) {
      text += '\n';
      for (std::size_t i = 0; i < children_.size(); ++i) {
        const std::string child_id = id + "." + std::to_string(i);
        children_[i]->append_view_node(text, indent + 2, child_id, ids, false);
        if (i + 1 < children_.size()) {
          text += ',';
        }
        text += '\n';
      }
      text += pad1;
    }
    text += ']';
    if (with_links) {
      text += ",\n";
      append_json_links(text, pad1, pad2, ids);
      append_json_transforms(text, pad1, pad2, ids);
    }
    text += '\n';
    text += pad;
    text += '}';
  }

  /// 写 `"key": ["a", "b"]`。
  ///
  /// @param text 追加目标
  /// @param pad1 键的缩进
  /// @param key JSON 键
  /// @param items 字符串列表
  static void append_json_quoted_list(
    std::string & text,
    const std::string & pad1,
    const char * key,
    const std::vector<const char *> & items)
  {
    text += pad1;
    text += '"';
    text += key;
    text += "\": [";
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (i != 0) {
        text += ", ";
      }
      text += plugin_detail::json_quote(items[i] != nullptr ? items[i] : "");
    }
    text += ']';
  }

  /// 写 `ports` 数组。
  static void append_json_ports(
    std::string & text,
    const std::string & pad1,
    const std::string & pad2,
    const std::vector<plugin_detail::PortInfo> & ports)
  {
    text += pad1;
    text += "\"ports\": [";
    if (ports.empty()) {
      text += ']';
      return;
    }
    text += '\n';
    for (std::size_t i = 0; i < ports.size(); ++i) {
      const plugin_detail::PortInfo & p = ports[i];
      text += pad2;
      text += "{\"dir\": ";
      text += plugin_detail::json_quote(p.is_out ? "out" : "in");
      text += ", \"topic\": ";
      text += plugin_detail::json_quote(
        p.topic != nullptr ? plugin_detail::type_label(*p.topic, true) : "?");
      text += ", \"symbol\": ";
      text += plugin_detail::json_quote(
        p.topic != nullptr ? plugin_detail::type_label(*p.topic, false) : "?");
      if (p.is_out) {
        text += p.is_strict ? ", \"strict\": true" : ", \"strict\": false";
      }
      text += '}';
      if (i + 1 < ports.size()) {
        text += ',';
      }
      text += '\n';
    }
    text += pad1;
    text += ']';
  }

  /// 写 `buses` 数组。
  static void append_json_bus_uses(
    std::string & text,
    const std::string & pad1,
    const std::string & pad2,
    const std::vector<plugin_detail::BusUse> & buses)
  {
    text += pad1;
    text += "\"buses\": [";
    if (buses.empty()) {
      text += ']';
      return;
    }
    text += '\n';
    for (std::size_t i = 0; i < buses.size(); ++i) {
      append_json_slot_object(
        text, pad2, buses[i].scope, buses[i].type, buses[i].topic, buses[i].writes, buses[i].reads);
      if (i + 1 < buses.size()) {
        text += ',';
      }
      text += '\n';
    }
    text += pad1;
    text += ']';
  }

  /// 写 `memories` 数组。
  static void append_json_memories(
    std::string & text,
    const std::string & pad1,
    const std::string & pad2,
    const std::vector<plugin_detail::MemoryInfo> & memories)
  {
    text += pad1;
    text += "\"memories\": [";
    if (memories.empty()) {
      text += ']';
      return;
    }
    text += '\n';
    for (std::size_t i = 0; i < memories.size(); ++i) {
      append_json_slot_object(
        text, pad2, memories[i].scope, memories[i].type, memories[i].topic);
      if (i + 1 < memories.size()) {
        text += ',';
      }
      text += '\n';
    }
    text += pad1;
    text += ']';
  }

  /// 输出槽位信息，按读写标记追加 writes / reads 字段。
  static void append_json_slot_object(
    std::string & text,
    const std::string & pad2,
    const char * scope,
    const std::type_info * type,
    const std::type_info * topic,
    bool writes = false,
    bool reads = false)
  {
    text += pad2;
    text += "{\"scope\": ";
    text += plugin_detail::json_quote(scope != nullptr ? scope : "");
    text += ", \"type\": ";
    text += plugin_detail::json_quote(
      type != nullptr ? plugin_detail::type_label(*type, true) : "?");
    text += ", \"topic\": ";
    text += plugin_detail::json_quote(
      topic != nullptr ? plugin_detail::type_label(*topic, true) : "?");
    text += ", \"symbol\": ";
    text += plugin_detail::json_quote(
      topic != nullptr ? plugin_detail::type_label(*topic, false) : "?");
    if (writes) {
      text += ", \"writes\": true";
    }
    if (reads) {
      text += ", \"reads\": true";
    }
    text += '}';
  }

  /// 写链顶 `links`：Port 实线 + Bus 虚线。
  ///
  /// @param text 追加目标
  /// @param pad1 `links` 键缩进
  /// @param pad2 元素缩进
  /// @param ids 组件到路径 id
  void append_json_links(
    std::string & text,
    const std::string & pad1,
    const std::string & pad2,
    const std::unordered_map<const IPlugin *, std::string> & ids) const
  {
    text += pad1;
    text += "\"links\": [";
    std::vector<std::string> items;
    std::vector<plugin_detail::PortInfo> ports;
    gather_ports(ports);
    struct PortEdge
    {
      const std::type_info * topic = nullptr;
      const IPlugin * from = nullptr;
      const IPlugin * to = nullptr;
    };
    std::unordered_map<std::string, PortEdge> port_edges;
    for (const plugin_detail::PortInfo & p : ports) {
      if (p.topic == nullptr) {
        continue;
      }
      PortEdge & edge = port_edges[p.topic->name()];
      edge.topic = p.topic;
      if (p.is_out) {
        edge.from = p.node;
      } else {
        edge.to = p.node;
      }
    }
    const auto owner_id = [&ids](const IPlugin * node) {
      if (node == nullptr) {
        return std::string{"?"};
      }
      const auto it = ids.find(node);
      return it != ids.end() ? it->second : std::string{"?"};
    };
    for (const auto & kv : port_edges) {
      // 无连接（缺发送端或接收端）的 Port 边不在 StructView 中输出。
      if (kv.second.from == nullptr || kv.second.to == nullptr) {
        continue;
      }
      std::string item = pad2;
      item += "{\"kind\": \"port\", \"topic\": ";
      item += plugin_detail::json_quote(
        plugin_detail::type_label(*kv.second.topic, true));
      item += ", \"from\": ";
      item += plugin_detail::json_quote(owner_id(kv.second.from));
      item += ", \"to\": ";
      item += plugin_detail::json_quote(owner_id(kv.second.to));
      item += '}';
      items.push_back(std::move(item));
    }

    std::vector<plugin_detail::MemoryInfo> memories;
    gather_memories(memories);
    std::vector<plugin_detail::BusUse> buses;
    gather_buses(buses);
    struct BusEdge
    {
      const char * scope = "";
      const std::type_info * type = nullptr;
      const std::type_info * topic = nullptr;
      const IPlugin * host = nullptr;
      std::vector<const IPlugin *> clients;
    };
    std::unordered_map<std::string, BusEdge> bus_edges;
    const auto local_host = [](const IPlugin * node) -> const IPlugin * {
      if (node == nullptr) {
        return nullptr;
      }
      if (std::string_view(node->layer_name()) == "Process" && node->parent_plugin_ != nullptr) {
        return node->parent_plugin_;
      }
      return node;
    };
    const auto bus_key = [](const char * scope, const std::type_info * topic, const IPlugin * host) {
      std::string key = scope != nullptr ? scope : "";
      key += '\0';
      key += topic != nullptr ? topic->name() : "";
      if (scope != nullptr && std::string_view(scope) == plugin_detail::kBusLocal) {
        key += '\0';
        key += std::to_string(reinterpret_cast<std::uintptr_t>(host));
      }
      return key;
    };
    for (const plugin_detail::MemoryInfo & mem : memories) {
      if (mem.scope != nullptr && std::string_view(mem.scope) == plugin_detail::kBusTransform) {
        continue;
      }
      BusEdge & edge = bus_edges[bus_key(mem.scope, mem.topic, mem.host)];
      edge.scope = mem.scope;
      edge.type = mem.type;
      edge.topic = mem.topic;
      edge.host = mem.host;
    }
    for (const plugin_detail::BusUse & used : buses) {
      if (used.scope != nullptr && std::string_view(used.scope) == plugin_detail::kBusTransform) {
        continue;
      }
      BusEdge & edge = bus_edges[bus_key(used.scope, used.topic, local_host(used.node))];
      if (edge.topic == nullptr) {
        edge.scope = used.scope;
        edge.type = used.type;
        edge.topic = used.topic;
      }
      edge.clients.push_back(used.node);
    }
    for (const auto & kv : bus_edges) {
      std::string item = pad2;
      item += "{\"kind\": \"bus\", \"scope\": ";
      item += plugin_detail::json_quote(kv.second.scope != nullptr ? kv.second.scope : "");
      item += ", \"type\": ";
      item += plugin_detail::json_quote(
        kv.second.type != nullptr ? plugin_detail::type_label(*kv.second.type, true)
                                  : "?");
      item += ", \"topic\": ";
      item += plugin_detail::json_quote(
        kv.second.topic != nullptr ? plugin_detail::type_label(*kv.second.topic, true)
                                   : "?");
      item += ", \"host\": ";
      item += plugin_detail::json_quote(owner_id(kv.second.host));
      item += ", \"clients\": [";
      for (std::size_t i = 0; i < kv.second.clients.size(); ++i) {
        if (i != 0) {
          item += ", ";
        }
        item += plugin_detail::json_quote(owner_id(kv.second.clients[i]));
      }
      item += "]}";
      items.push_back(std::move(item));
    }

    if (items.empty()) {
      text += ']';
      return;
    }
    text += '\n';
    for (std::size_t i = 0; i < items.size(); ++i) {
      text += items[i];
      if (i + 1 < items.size()) {
        text += ',';
      }
      text += '\n';
    }
    text += pad1;
    text += ']';
  }

  /// 写顶层独立 `transforms` 数组（仅当存在 TF 槽位或 TF 客户端时输出）。
  void append_json_transforms(
    std::string & text,
    const std::string & pad1,
    const std::string & pad2,
    const std::unordered_map<const IPlugin *, std::string> & ids) const
  {
    std::vector<plugin_detail::MemoryInfo> memories;
    gather_memories(memories);
    std::vector<plugin_detail::BusUse> buses;
    gather_buses(buses);

    struct TfClient
    {
      const IPlugin * node = nullptr;
      bool reads = false;
      bool writes = false;
    };
    struct TfEntry
    {
      const std::type_info * topic = nullptr;
      bool is_static = false;
      std::size_t capacity = 0;
      std::vector<TfClient> clients;
    };
    std::vector<std::string> order;
    std::unordered_map<std::string, TfEntry> entries;

    for (const auto & mem : memories) {
      if (mem.scope == nullptr || std::string_view(mem.scope) != plugin_detail::kBusTransform) {
        continue;
      }
      const std::string key = mem.topic != nullptr ? mem.topic->name() : "";
      if (entries.find(key) == entries.end()) {
        order.push_back(key);
      }
      TfEntry & e = entries[key];
      e.topic = mem.topic;
      e.is_static = mem.is_static;
      e.capacity = mem.capacity;
    }
    for (const auto & used : buses) {
      if (used.scope == nullptr || std::string_view(used.scope) != plugin_detail::kBusTransform) {
        continue;
      }
      const std::string key = used.topic != nullptr ? used.topic->name() : "";
      if (entries.find(key) == entries.end()) {
        order.push_back(key);
      }
      TfEntry & e = entries[key];
      if (e.topic == nullptr) {
        e.topic = used.topic;
      }
      bool merged = false;
      for (auto & c : e.clients) {
        if (c.node == used.node) {
          c.reads = c.reads || used.reads;
          c.writes = c.writes || used.writes;
          merged = true;
          break;
        }
      }
      if (!merged) {
        e.clients.push_back(TfClient{used.node, used.reads, used.writes});
      }
    }

    std::vector<std::string> connected_order;
    for (const auto & key : order) {
      if (!entries[key].clients.empty()) {
        connected_order.push_back(key);
      }
    }
    if (connected_order.empty()) {
      return;
    }

    const auto owner_id = [&ids](const IPlugin * node) -> std::string {
      if (node == nullptr) {
        return "";
      }
      const auto it = ids.find(node);
      return it == ids.end() ? "" : it->second;
    };

    text += ",\n";
    text += pad1;
    text += "\"transforms\": [\n";
    for (std::size_t i = 0; i < connected_order.size(); ++i) {
      const TfEntry & e = entries[connected_order[i]];
      text += pad2;
      text += "{\"topic\": ";
      text += plugin_detail::json_quote(
        e.topic != nullptr ? plugin_detail::type_label(*e.topic, true) : "?");
      text += ", \"static\": ";
      text += e.is_static ? "true" : "false";
      text += ", \"capacity\": ";
      text += std::to_string(e.capacity);
      text += ", \"clients\": [";
      for (std::size_t j = 0; j < e.clients.size(); ++j) {
        if (j != 0) {
          text += ", ";
        }
        text += "{\"id\": ";
        text += plugin_detail::json_quote(owner_id(e.clients[j].node));
        text += ", \"reads\": ";
        text += e.clients[j].reads ? "true" : "false";
        text += ", \"writes\": ";
        text += e.clients[j].writes ? "true" : "false";
        text += "}";
      }
      text += "]}";
      if (i + 1 < connected_order.size()) {
        text += ',';
      }
      text += '\n';
    }
    text += pad1;
    text += ']';
  }

  /// @return 可视化用 JSON
  std::string format_view() const
  {
    std::string text;
    std::unordered_map<const IPlugin *, std::string> ids;
    append_view_node(text, 0, "0", ids, parent_plugin_ == nullptr);
    text += '\n';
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
  std::vector<plugin_detail::BusUse> bus_uses_;
  std::atomic<bool> inited_{false};
  std::atomic<bool> stop_{false};
  bool topology_bound_ = false;
  bool startup_unverified_ = false;
  bool stop_complete_ = false;
  std::mutex mu_;
  std::condition_variable cv_;
  std::exception_ptr worker_error_;
};

inline void plugin_detail::note_bus(
  IPlugin & node,
  const char * scope,
  const std::type_info & type,
  const std::type_info & topic,
  bool reads,
  bool writes)
{
  node.note_bus(scope, type, topic, reads, writes);
}

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_IPLUGIN_HPP
