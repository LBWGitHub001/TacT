#ifndef TACT_COMPONENT_PARAM_TABLE_MODULE_HPP
#define TACT_COMPONENT_PARAM_TABLE_MODULE_HPP

#ifndef TACT_WITH_YAML
#error "ParamTableModule 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include "tact/component/module.hpp"
#include "tact/component/param_table.hpp"
#include "tact/component/process.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/trigger/timer.hpp"

#ifdef TACT_WITH_OMNISCOPE
#include <nlohmann/json.hpp>
#include <omniscope/omniscope.hpp>
#endif

#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

namespace tact
{

template <typename Parent>
struct ParamTableTune;

#ifdef TACT_WITH_OMNISCOPE
/// 把 JSON 值收成表里已有键的存储类型。
///
/// @param stored 当前键的变体，决定目标类型
/// @param value `{"param","value"}` 里的 `value`
/// @return 与 `stored` 同类型的新值
/// @throws nlohmann::json::exception 或 std::runtime_error 值无法落到存储类型
inline ParamValue json_to_param(const ParamValue & stored, const nlohmann::json & value)
{
  return std::visit(
    [&](const auto & current) -> ParamValue {
      using Stored = std::decay_t<decltype(current)>;
      if constexpr (std::is_same_v<Stored, bool>) {
        return value.get<bool>();
      } else if constexpr (std::is_same_v<Stored, int>) {
        if (value.is_number_integer()) {
          return value.get<int>();
        }
        const double d = value.get<double>();
        const int n = static_cast<int>(d);
        if (d != static_cast<double>(n)) {
          throw std::runtime_error("整数参数收到小数");
        }
        return n;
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

/// 一拍把 OmniScope 队列里的改值写进 `ParamTable`。没有 OmniScope 时为空操作。
///
/// 协议是 `{"param":"...","value":...}`。键必须已经在表里。
///
/// @tparam Parent 父参数 Module
template <typename Parent>
struct ParamTableTune : Process<Parent>
{
#ifdef TACT_WITH_OMNISCOPE
  std::int64_t seq = 0;
#endif

  /// @param parent 父参数 Module
  explicit ParamTableTune(Parent & parent) : Process<Parent>(parent) {}

  /// 消费队列中带 `param` / `value` 的 JSON。其它报文原样丢弃。
  void apply()
  {
#ifdef TACT_WITH_OMNISCOPE
    auto * table = this->parent().table;
    nlohmann::json data;
    while (omniscope::poll_json(data)) {
      if (!data.contains("param") || !data.contains("value")) {
        continue;
      }
      const std::string key = data.at("param").template get<std::string>();
      ParamTable next = table->value();
      next.set(key, json_to_param(next.at(key), data.at("value")));
      table->put(Timestamp{++seq}, std::move(next));
    }
#endif
  }
};

/// 运行期参数调节。无业务端口，只轮询 OmniScope 并写回 `ParamTable`。
///
/// YAML 建表由 `ParamTableServer` 在启动时 `publish`。本模块不能增删键。
///
/// @tparam App 装配根
template <typename App>
struct ParamTableModule : Module<App, Timer<50>>
{
  using Base = Module<App, Timer<50>>;
  using typename Base::GlobalAccess;
  using TableBus = GlobalBus<ParamTable, ParamTableTopic>;

  TableBus * table = nullptr;
  ParamTableTune<ParamTableModule> tune;

  /// @param parent 装配根，声明顺序在 `ParamTableServer` 之后
  explicit ParamTableModule(App & parent) : Base(parent), tune(*this) {}

  void init() override { CREATE_GLOBAL_BUS(table); }

  void run() override { tune.apply(); }
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARAM_TABLE_MODULE_HPP
