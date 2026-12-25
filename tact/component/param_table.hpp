#ifndef TACT_COMPONENT_PARAM_TABLE_HPP
#define TACT_COMPONENT_PARAM_TABLE_HPP

#ifndef TACT_WITH_YAML
#error "ParamTable 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include <yaml-cpp/yaml.h>

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "tact/core/data/topic.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/memory/bus.hpp"

namespace tact
{

/// 展平后的参数值。运行期不能改成另一种类型。
using ParameterValue = std::variant<bool, int, double, std::string, std::vector<double>>;

/// 参数表总线的 Topic。整份 YAML 只占这一条 GlobalBus。
using ParamTopic = Topic<"ParamTopic">;

namespace param_detail
{

template <typename T>
struct LiveCell
{
  LiveCell() = default;
  explicit LiveCell(const T & init) : val(init) {}

  T load() const
  {
    std::lock_guard<std::mutex> lock(mu);
    return val;
  }

  void store(const T & v)
  {
    std::lock_guard<std::mutex> lock(mu);
    val = v;
  }

  mutable std::mutex mu;
  T val{};
};

template <typename T>
struct AtomicLiveCell
{
  AtomicLiveCell() = default;
  explicit AtomicLiveCell(T init) : atomic_val(init) {}

  T load() const { return atomic_val.load(std::memory_order_acquire); }
  void store(T v) { atomic_val.store(v, std::memory_order_release); }

  std::atomic<T> atomic_val{};
};

template <>
struct LiveCell<bool> : AtomicLiveCell<bool>
{
  using AtomicLiveCell<bool>::AtomicLiveCell;
};

template <>
struct LiveCell<int> : AtomicLiveCell<int>
{
  using AtomicLiveCell<int>::AtomicLiveCell;
};

template <>
struct LiveCell<double> : AtomicLiveCell<double>
{
  using AtomicLiveCell<double>::AtomicLiveCell;
};

inline std::string normalize_prefix(std::string prefix)
{
  while (!prefix.empty() && prefix.back() == '.') {
    prefix.pop_back();
  }
  return prefix;
}

template <typename Fn>
inline void for_each_prefix(const std::string & key, Fn && fn)
{
  fn(std::string{});
  std::size_t pos = 0;
  while ((pos = key.find('.', pos)) != std::string::npos) {
    fn(key.substr(0, pos));
    ++pos;
  }
  if (!key.empty()) {
    fn(key);
  }
}

struct ParamLiveStore
{
  using CellVariant = std::variant<
    std::unique_ptr<LiveCell<bool>>,
    std::unique_ptr<LiveCell<int>>,
    std::unique_ptr<LiveCell<double>>,
    std::unique_ptr<LiveCell<std::string>>,
    std::unique_ptr<LiveCell<std::vector<double>>>>;

  std::map<std::string, CellVariant> cells;
  std::unordered_map<std::string, std::unique_ptr<std::atomic<std::uint64_t>>> prefix_gens;

  void init_from(const std::map<std::string, ParameterValue> & values)
  {
    for (const auto & [k, v] : values) {
      std::visit(
        [&](const auto & typed_val) {
          using V = std::decay_t<decltype(typed_val)>;
          cells.emplace(k, std::make_unique<LiveCell<V>>(typed_val));
        },
        v);
      for_each_prefix(k, [&](const std::string & p) {
        prefix_gens.try_emplace(p, std::make_unique<std::atomic<std::uint64_t>>(1));
      });
    }
  }

  void update(const std::string & key, const ParameterValue & value)
  {
    const auto it = cells.find(key);
    if (it == cells.end()) {
      return;
    }
    std::visit(
      [&](const auto & typed_val) {
        using V = std::decay_t<decltype(typed_val)>;
        if (auto * ptr = std::get_if<std::unique_ptr<LiveCell<V>>>(&it->second)) {
          (*ptr)->store(typed_val);
        }
      },
      value);
    for_each_prefix(key, [&](const std::string & p) {
      if (const auto pit = prefix_gens.find(p); pit != prefix_gens.end() && pit->second) {
        pit->second->fetch_add(1, std::memory_order_release);
      }
    });
  }

  const std::atomic<std::uint64_t> * find_prefix_gen(const std::string & norm_prefix) const
  {
    const auto it = prefix_gens.find(norm_prefix);
    return it == prefix_gens.end() ? nullptr : it->second.get();
  }
};

}  // namespace param_detail

/// 参数热调参只读类指针句柄。
///
/// 通过 `ParamTable::ref<T>(key)` 或 `ParamReader::ref<T>(key)` 获取一次后，
/// 热路径直接解引用 `*ref` 即可无锁读取 OmniScope / `Parameter::set` 写入的最新值，
/// 无需任何额外轮询代码。
template <typename T>
class ParamRef
{
 public:
  ParamRef() = default;

  ParamRef(
    std::shared_ptr<const param_detail::ParamLiveStore> store,
    const param_detail::LiveCell<T> * cell)
      : store_(std::move(store)), cell_(cell)
  {}

  bool bound() const noexcept { return cell_ != nullptr; }

  T get() const
  {
    return diag::require_bound(cell_, "ParamRef 句柄未绑定").load();
  }

  T operator*() const { return get(); }

  operator T() const { return get(); }

 private:
  std::shared_ptr<const param_detail::ParamLiveStore> store_;
  const param_detail::LiveCell<T> * cell_ = nullptr;
};

/// 启动时由 YAML 建立的字符串键值表。运行期只能改已有键的值。
///
/// 嵌套 map 展成点号键，如 `ekf.q_xyz_acc_var`、`roi.x`。序列保持为一个键上的
/// `vector<double>`。角度仍按 YAML 原单位（度）存放，组装结构体时再换成弧度。
class ParamTable
{
public:
  /// 递归展平 YAML 根节点。根必须是 map。
  ///
  /// @param node 完整配置
  /// @return 键已冻结、代数为 0 的表
  /// @throws YAML::Exception 标量或序列无法落到允许的值类型
  static ParamTable from_yaml(const YAML::Node & node)
  {
    ParamTable table;
    flatten(node, "", table.values_);
    table.live_store_ = std::make_shared<param_detail::ParamLiveStore>();
    table.live_store_->init_from(table.values_);
    for (const auto & [k, _] : table.values_) {
      param_detail::for_each_prefix(k, [&](const std::string & p) {
        table.prefix_generations_[p] = 1;
      });
    }
    return table;
  }

  /// @param key 点号路径
  /// @return 表里是否有这个键
  bool contains(const std::string & key) const { return values_.find(key) != values_.end(); }

  /// 按名取得该键上的变量。返回表内存储的引用，拿到非 const 表的一方可以改。
  ///
  /// @param key 点号路径
  /// @return 该键当前值的引用
  /// @throws std::runtime_error 键不存在
  [[deprecated("请使用 set() 修改参数以保证 ParamRef 与前缀版本号同步")]]
  ParameterValue & get(const std::string & key)
  {
    const auto it = values_.find(key);
    if (it == values_.end()) {
      diag::fail_runtime(diag::E5002, "必需键不存在", key);
    }
    return it->second;
  }

  /// @param key 点号路径
  /// @return 该键当前值的只读引用
  /// @throws std::runtime_error 键不存在
  const ParameterValue & get(const std::string & key) const
  {
    const auto it = values_.find(key);
    if (it == values_.end()) {
      diag::fail_runtime(diag::E5002, "必需键不存在", key);
    }
    return it->second;
  }

  /// 仅更新当前快照内容（不推进 live_store_ 原子槽位与前缀版本号）。
  /// 供 `Parameter::set` 先发布快照再同步 live_store_，防止读者观察到短暂撕裂。
  void set_snapshot_only(const std::string & key, ParameterValue value)
  {
    const auto it = values_.find(key);
    if (it == values_.end()) {
      diag::fail_runtime(diag::E5002, "必需键不存在", key);
    }
    if (it->second.index() != value.index()) {
      diag::fail_runtime(diag::E5008, "运行期更新试图改变原类型", key);
    }
    it->second = std::move(value);
    ++generation_;
    param_detail::for_each_prefix(key, [&](const std::string & p) {
      ++prefix_generations_[p];
    });
  }

  /// 将当前快照中 `key` 的值推送到稳定原子槽位并 release 递增前缀版本号。
  void publish_live(const std::string & key) const
  {
    if (!live_store_) {
      return;
    }
    const auto it = values_.find(key);
    if (it != values_.end()) {
      live_store_->update(key, it->second);
    }
  }

  /// 改已有键的值。类型必须与建表时相同。
  ///
  /// @param key 点号路径
  /// @param value 新值
  /// @throws std::runtime_error 键不存在或类型改变
  void set(const std::string & key, ParameterValue value)
  {
    set_snapshot_only(key, std::move(value));
    publish_live(key);
  }

  /// @param key 点号路径
  /// @return 该键当前存储的变体
  /// @throws std::runtime_error 键不存在
  const ParameterValue & at(const std::string & key) const { return get(key); }

  /// 按值读取。类型必须与建表时相同，不会把 double 转成 int。
  template <typename T>
  T get_as(const std::string & key) const
  {
    constexpr bool supported = []<typename... Values>(std::variant<Values...> *) {
      return (std::is_same_v<T, Values> || ...);
    }(static_cast<ParameterValue *>(nullptr));
    if constexpr (supported) {
      const ParameterValue & stored = get(key);
      if (!std::holds_alternative<T>(stored)) {
        diag::fail_runtime(diag::E5003, "实际类型与读取类型不同", key);
      }
      return std::get<T>(stored);
    } else {
      static_assert(supported, "[TACT-E5001] 请求了不支持的参数类型");
    }
  }

  /// 获取类指针热调参句柄。键不存在或类型不匹配则抛异常。
  template <typename T>
  ParamRef<T> ref(const std::string & key) const
  {
    constexpr bool supported = []<typename... Values>(std::variant<Values...> *) {
      return (std::is_same_v<T, Values> || ...);
    }(static_cast<ParameterValue *>(nullptr));
    if constexpr (supported) {
      const ParameterValue & stored = get(key);
      if (!std::holds_alternative<T>(stored)) {
        diag::fail_runtime(diag::E5003, "实际类型与读取类型不同", key);
      }
      if (!live_store_) {
        diag::fail_runtime(diag::E5005, "参数表实时槽位未初始化", key);
      }
      const auto it = live_store_->cells.find(key);
      if (it == live_store_->cells.end()) {
        diag::fail_runtime(diag::E5002, "必需键不存在", key);
      }
      const auto * cell_ptr = std::get_if<std::unique_ptr<param_detail::LiveCell<T>>>(&it->second);
      if (cell_ptr == nullptr || !(*cell_ptr)) {
        diag::fail_runtime(diag::E5003, "实际类型与读取类型不同", key);
      }
      return ParamRef<T>(live_store_, cell_ptr->get());
    } else {
      static_assert(supported, "[TACT-E5001] 请求了不支持的参数类型");
    }
  }

  /// 查询指定点号前缀的局部版本号（末尾多余 '.' 自动去除）。
  /// 前缀不存在时抛出 std::runtime_error（fail-fast）。
  std::uint64_t prefix_generation(const std::string & prefix) const
  {
    const std::string norm = param_detail::normalize_prefix(prefix);
    const auto it = prefix_generations_.find(norm);
    if (it == prefix_generations_.end()) {
      diag::fail_runtime(diag::E5002, "监听的参数前缀不存在", prefix);
    }
    return it->second;
  }

  /// 获取指定前缀对应的稳定原子版本号槽位（供 ParamWatcher 实现真正无锁读取）。
  std::pair<std::shared_ptr<const param_detail::ParamLiveStore>, const std::atomic<std::uint64_t> *>
  live_prefix_gen(const std::string & prefix) const
  {
    const std::string norm = param_detail::normalize_prefix(prefix);
    if (!live_store_) {
      diag::fail_runtime(diag::E5005, "参数表实时槽位未初始化", prefix);
    }
    const auto * cell = live_store_->find_prefix_gen(norm);
    if (cell == nullptr) {
      diag::fail_runtime(diag::E5002, "监听的参数前缀不存在", prefix);
    }
    return {live_store_, cell};
  }

  /// @return 成功 `set` 的次数。组装侧用它判断要不要写回算法对象。
  std::uint64_t generation() const { return generation_; }

  /// 代数变化时记下新值并返回 true，否则返回 false。
  ///
  /// @param seen 调用方上次处理过的代数，传入 `max` 时第一次必为 true
  /// @return 表比 `seen` 新
  bool advanced(std::uint64_t & seen) const
  {
    if (generation_ == seen) {
      return false;
    }
    seen = generation_;
    return true;
  }

private:
  std::map<std::string, ParameterValue> values_;
  std::uint64_t generation_ = 0;
  std::shared_ptr<param_detail::ParamLiveStore> live_store_;
  std::unordered_map<std::string, std::uint64_t> prefix_generations_;

  static bool is_bool_scalar(const std::string & text)
  {
    return text == "true" || text == "True" || text == "TRUE" || text == "yes" || text == "Yes" ||
           text == "YES" || text == "false" || text == "False" || text == "FALSE" || text == "no" ||
           text == "No" || text == "NO";
  }

  static ParameterValue parse_scalar(const YAML::Node & node)
  {
    const std::string text = node.Scalar();
    // 显式引号包裹的标量在 yaml-cpp 中 Tag() 为 "!"，应保留为字符串。
    if (node.Tag() == "!") {
      return text;
    }
    if (is_bool_scalar(text)) {
      return node.as<bool>();
    }
    // 带小数点或指数的先当 double，失败再当字符串，避免把模型路径当成数字。
    if (text.find_first_of(".eE") != std::string::npos) {
      try {
        return node.as<double>();
      } catch (const YAML::Exception &) {
        return text;
      }
    }
    try {
      return node.as<int>();
    } catch (const YAML::Exception &) {
      try {
        return node.as<double>();
      } catch (const YAML::Exception &) {
        return text;
      }
    }
  }

  static void flatten(
    const YAML::Node & node, const std::string & prefix, std::map<std::string, ParameterValue> & out)
  {
    if (node.IsMap()) {
      for (auto it = node.begin(); it != node.end(); ++it) {
        const std::string key = it->first.as<std::string>();
        const std::string path = prefix.empty() ? key : prefix + "." + key;
        flatten(it->second, path, out);
      }
      return;
    }
    if (node.IsSequence()) {
      std::vector<double> values;
      values.reserve(node.size());
      for (const auto & item : node) {
        values.push_back(item.as<double>());
      }
      out[prefix] = std::move(values);
      return;
    }
    if (node.IsScalar()) {
      out[prefix] = parse_scalar(node);
    }
  }
};

/// 可选参数约束。加载后调用 `apply`，或挂到 `Parameter` 上在运行期 `set()` 时拦截越界值。
class ParamSchema
{
 public:
  ParamSchema & require_bool(std::string key)
  {
    add({std::move(key), 0});
    return *this;
  }

  ParamSchema & require_int(std::string key)
  {
    add({std::move(key), 1});
    return *this;
  }

  ParamSchema & require_int(std::string key, int lo, int hi)
  {
    if (!(lo <= hi)) diag::fail_runtime(diag::E5006, "参数范围无效", key);
    Rule rule{std::move(key), 1};
    rule.has_range = true;
    rule.int_lo = lo;
    rule.int_hi = hi;
    add(std::move(rule));
    return *this;
  }

  ParamSchema & require_double(std::string key)
  {
    add({std::move(key), 2});
    return *this;
  }

  ParamSchema & require_double(std::string key, double lo, double hi)
  {
    if (!(lo <= hi)) diag::fail_runtime(diag::E5006, "参数范围无效", key);
    Rule rule{std::move(key), 2};
    rule.has_range = true;
    rule.lo = lo;
    rule.hi = hi;
    add(std::move(rule));
    return *this;
  }

  ParamSchema & require_string(std::string key)
  {
    add({std::move(key), 3});
    return *this;
  }

  ParamSchema & require_vector(std::string key)
  {
    add({std::move(key), 4});
    return *this;
  }

  ParamSchema & require_vector(std::string key, std::size_t expected_size)
  {
    Rule rule{std::move(key), 4};
    rule.has_size = true;
    rule.expected_size = expected_size;
    add(std::move(rule));
    return *this;
  }

  /// 对单个键值执行已声明规则校验（未在 schema 中约束的键放行）。
  void validate_value(const std::string & key, const ParameterValue & value) const
  {
    for (const Rule & rule : rules_) {
      if (rule.key != key) {
        continue;
      }
      if (value.index() != rule.type_index) {
        diag::fail_runtime(diag::E5003, "实际类型与读取类型不同", key);
      }
      if (rule.type_index == 1 && rule.has_range) {
        const int v = std::get<int>(value);
        if (!(v >= rule.int_lo && v <= rule.int_hi)) {
          diag::fail_runtime(diag::E5006, "参数值超出已声明范围", key);
        }
      } else if (rule.type_index == 2 && rule.has_range) {
        const double v = std::get<double>(value);
        if (!(v >= rule.lo && v <= rule.hi)) {
          diag::fail_runtime(diag::E5006, "参数值超出已声明范围", key);
        }
      } else if (rule.type_index == 4 && rule.has_size) {
        const auto & vec = std::get<std::vector<double>>(value);
        if (vec.size() != rule.expected_size) {
          diag::fail_runtime(diag::E5006, "向量参数长度与声明不符", key);
        }
      }
    }
  }

  void apply(const ParamTable & table) const
  {
    for (const Rule & rule : rules_) {
      if (!table.contains(rule.key)) {
        diag::fail_runtime(diag::E5002, "必需键不存在", rule.key);
      }
      validate_value(rule.key, table.get(rule.key));
    }
  }

 private:
  struct Rule
  {
    std::string key;
    std::size_t type_index = 0;
    bool has_range = false;
    double lo = 0;
    double hi = 0;
    int int_lo = 0;
    int int_hi = 0;
    bool has_size = false;
    std::size_t expected_size = 0;
  };
  void add(Rule next)
  {
    for (const auto & existing : rules_) {
      if (existing.key == next.key && existing.type_index != next.type_index)
        diag::fail_runtime(diag::E5007, "同一键被声明为不同类型", next.key);
    }
    rules_.push_back(std::move(next));
  }

  std::vector<Rule> rules_;
};

/// 只读参数读取器。`initParam(params)` 绑定当前应用的参数表。
///
/// `value()` 返回的引用有效到下一次覆盖该总线最新槽，或本读取器销毁。
/// `get` 按值拷贝，不受后续 `Parameter::set` 影响。
class ParamReader
{
 public:
  GlobalBus<ParamTable, ParamTopic>::ReadOnly table;

  /// 当前参数快照。尚未发布或未绑定则抛异常。
  const ParamTable & value() const
  {
    if (!table.bound()) {
      diag::fail_runtime(diag::E5004, "参数读取器尚未绑定");
    }
    const auto * snapshot = table.latest();
    if (!snapshot) diag::fail(diag::E5005, "参数提供者尚未发布，请检查 Parameter 和初始化顺序");
    return *snapshot;
  }

  template <typename T>
  T get(const std::string & key) const
  {
    return value().get_as<T>(key);
  }

  /// 仅当键缺失时使用默认值。未绑定、类型错误仍抛异常。
  template <typename T>
  T get_or(const std::string & key, T fallback) const
  {
    const ParamTable & snapshot = value();
    if (!snapshot.contains(key)) {
      return fallback;
    }
    return snapshot.get_as<T>(key);
  }

  /// 获取类指针热调参句柄（零样板代码，热路径直接 `*ref` 无锁读取最新值）。
  template <typename T>
  ParamRef<T> ref(const std::string & key) const
  {
    return value().ref<T>(key);
  }

  /// 创建按点号前缀监听的参数变化监视器（用于强耦合/派生对象安全成组热重载）。
  /// 构造时立即校验前缀存在（不存在抛异常）；首次 `changed()` 返回 true。
  class ParamWatcher
  {
   public:
    ParamWatcher() = default;

    ParamWatcher(GlobalBus<ParamTable, ParamTopic>::ReadOnly tbl, std::string prefix)
        : table_(tbl), prefix_(param_detail::normalize_prefix(std::move(prefix)))
    {
      // 构造时 fail-fast 校验前缀存在，并绑定稳定原子版本号槽位。
      const auto * snapshot = table_.latest();
      if (!snapshot) {
        diag::fail(diag::E5005, "参数提供者尚未发布，请检查 Parameter 和初始化顺序");
      }
      auto [store, gen_cell] = snapshot->live_prefix_gen(prefix_);
      store_ = std::move(store);
      gen_cell_ = gen_cell;
    }

    bool bound() const noexcept { return table_.bound() && gen_cell_ != nullptr; }

    /// 检查所监听前缀下的参数是否发生变化（无锁原子整数比较）。首次调用必返回 true。
    bool changed()
    {
      if (!bound()) {
        diag::fail_runtime(diag::E5004, "ParamWatcher 尚未绑定");
      }
      const std::uint64_t cur = gen_cell_->load(std::memory_order_acquire);
      if (cur == last_gen_) {
        return false;
      }
      last_gen_ = cur;
      return true;
    }

    const ParamTable & table() const
    {
      if (!table_.bound()) {
        diag::fail_runtime(diag::E5004, "ParamWatcher 尚未绑定");
      }
      const auto * snapshot = table_.latest();
      if (!snapshot) {
        diag::fail(diag::E5005, "参数提供者尚未发布，请检查 Parameter 和初始化顺序");
      }
      return *snapshot;
    }

   private:
    GlobalBus<ParamTable, ParamTopic>::ReadOnly table_;
    std::string prefix_;
    std::shared_ptr<const param_detail::ParamLiveStore> store_;
    const std::atomic<std::uint64_t> * gen_cell_ = nullptr;
    std::uint64_t last_gen_ = 0;
  };

  ParamWatcher watch(std::string prefix) const
  {
    if (!table.bound()) {
      diag::fail_runtime(diag::E5004, "参数读取器尚未绑定");
    }
    return ParamWatcher(table, std::move(prefix));
  }
};

using ParamWatcher = ParamReader::ParamWatcher;

}  // namespace tact

#endif  // TACT_COMPONENT_PARAM_TABLE_HPP
