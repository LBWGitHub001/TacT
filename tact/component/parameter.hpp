#ifndef TACT_COMPONENT_PARAMETER_HPP
#define TACT_COMPONENT_PARAMETER_HPP

#ifndef TACT_WITH_YAML
#error "Parameter 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include <yaml-cpp/yaml.h>

#include "tact/component/module.hpp"
#include "tact/component/param_table.hpp"
#include "tact/core/data/timestamp.hpp"

#ifdef TACT_WITH_OMNISCOPE
#include <nlohmann/json.hpp>
#include <omniscope/omniscope.hpp>
#endif

namespace tact
{

#ifdef TACT_WITH_OMNISCOPE
/// 把外部 JSON 值收成表里已有键的存储类型。
///
/// @param stored 当前键的变体，决定目标类型
/// @param value 改值报文里的新值
/// @return 与 `stored` 同类型的新值
inline ParameterValue json_to_param(const ParameterValue & stored, const nlohmann::json & value)
{
  return std::visit(
    [&](const auto & current) -> ParameterValue {
      using Stored = std::decay_t<decltype(current)>;
      if constexpr (std::is_same_v<Stored, bool>) {
        return value.get<bool>();
      } else if constexpr (std::is_same_v<Stored, int>) {
        if (value.is_number_integer()) {
          return value.get<int>();
        }
        return static_cast<int>(value.get<double>());
      } else if constexpr (std::is_same_v<Stored, double>) {
        return value.get<double>();
      } else if constexpr (std::is_same_v<Stored, std::string>) {
        return value.get<std::string>();
      } else {
        return value.get<std::vector<double>>();
      }
    },
    stored);
}
#endif

/// 唯一的参数组件。启动时把 YAML 展平进一张表，运行期按键改已有值。
///
/// Module：`Timer<50>`，无业务端口。内部只维护一条
/// `GlobalBus<ParamTable, Topic<"ParamTopic">>`。YAML 增删键不必改 Topic 或结构体声明；
/// 要用新键的 Module 自己 `get`。
///
/// 含换行的 `source` 按 YAML 文本解析，否则当文件路径。路径按原样打开。
/// 链接 `tact::omniscope` 时，每拍消费 `{"param","value"}` 并 `put` 新快照。
///
/// 翻译单元须先见到 `tact/trigger/timer.hpp`（`tact/tact.hpp` 已带上）。
/// 声明在消费者之前，init 先填后绑。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class Parameter : public Module<Parent, Timer<50>>
{
public:
  using Base = Module<Parent, Timer<50>>;
  using typename Base::GlobalAccess;
  using TableBus = GlobalBus<ParamTable, Topic<"ParamTopic">>;

  TableBus * table = nullptr;

  /// @param parent 装配根
  /// @param source 配置文件路径，或带换行的 YAML 文本
  Parameter(Parent & parent, std::string source)
  : Base(parent), source_(std::move(source))
  {
  }

  /// 载入 YAML、展平，建槽并写入时间戳 0 的初值。
  ///
  /// @throws YAML::Exception 文件打不开或语法错误
  void init() override
  {
    YAML::Node node;
    if (source_.find('\n') != std::string::npos) {
      node = YAML::Load(source_);
    } else {
      node = YAML::LoadFile(source_);
    }
    CREATE_GLOBAL_BUS(table);
    table->put(Timestamp{0}, ParamTable::from_yaml(node));
    this->template mark_global_write<ParamTable, Topic<"ParamTopic">>();
  }

  /// 消费外部改值请求。没有 OmniScope 时本拍为空。
  void run() override { apply_tune(); }

private:
  /// 诊断时保留 Parameter 角色，即使业务类改名也能识别。
  const char * view_role() const override { return "Parameter"; }

  /// 把队列里带 `param` / `value` 的报文写进表，并发布新快照。
  void apply_tune()
  {
#ifdef TACT_WITH_OMNISCOPE
    nlohmann::json data;
    while (omniscope::poll_json(data)) {
      if (!data.contains("param") || !data.contains("value")) {
        continue;
      }
      const std::string key = data.at("param").template get<std::string>();
      ParamTable next = table->value();
      next.set(key, json_to_param(next.get(key), data.at("value")));
      table->put(Timestamp{++seq_}, std::move(next));
      if (data.contains("request_id")) {
        nlohmann::json reply = {
          {"cmd", "tact.param.result"},
          {"ok", true},
          {"request_id", data.at("request_id")},
          {"param", key},
          {"value", data.at("value")}};
        omniscope::info("{}", reply.dump());
      }
    }
#endif
  }

  std::string source_;
  std::int64_t seq_ = 0;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARAMETER_HPP
