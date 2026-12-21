#ifndef TACT_COMPONENT_PARAM_TABLE_HPP
#define TACT_COMPONENT_PARAM_TABLE_HPP

#ifndef TACT_WITH_YAML
#error "ParamTable 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include <yaml-cpp/yaml.h>

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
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

  /// 改已有键的值。类型必须与建表时相同。
  ///
  /// @param key 点号路径
  /// @param value 新值
  /// @throws std::runtime_error 键不存在或类型改变
  void set(const std::string & key, ParameterValue value)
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

  static bool is_bool_scalar(const std::string & text)
  {
    return text == "true" || text == "True" || text == "TRUE" || text == "yes" || text == "Yes" ||
           text == "YES" || text == "false" || text == "False" || text == "FALSE" || text == "no" ||
           text == "No" || text == "NO";
  }

  static ParameterValue parse_scalar(const YAML::Node & node)
  {
    const std::string text = node.Scalar();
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

/// 可选参数约束。加载后调用 `apply` 检查必需键、类型和数值范围。
class ParamSchema
{
 public:
  ParamSchema & require_double(std::string key, double lo, double hi)
  {
    if (!(lo <= hi)) diag::fail_runtime(diag::E5006, "参数范围无效", key);
    add({std::move(key), 2, lo, hi});
    return *this;
  }

  ParamSchema & require_int(std::string key)
  {
    add({std::move(key), 1, 0, 0});
    return *this;
  }

  void apply(const ParamTable & table) const
  {
    for (const Rule & rule : rules_) {
      if (!table.contains(rule.key)) {
        diag::fail_runtime(diag::E5002, "必需键不存在", rule.key);
      }
      const ParameterValue & stored = table.get(rule.key);
      if (stored.index() != rule.type_index) {
        diag::fail_runtime(diag::E5003, "实际类型与读取类型不同", rule.key);
      }
      if (rule.type_index == 2) {
        const double v = std::get<double>(stored);
        if (!(v >= rule.lo && v <= rule.hi)) {
          diag::fail_runtime(diag::E5006, "参数值超出已声明范围", rule.key);
        }
      }
    }
  }

 private:
  struct Rule
  {
    std::string key;
    std::size_t type_index = 0;
    double lo = 0;
    double hi = 0;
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
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARAM_TABLE_HPP
