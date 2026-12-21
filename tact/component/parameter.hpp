#ifndef TACT_COMPONENT_PARAMETER_HPP
#define TACT_COMPONENT_PARAMETER_HPP

#ifndef TACT_WITH_YAML
#error "Parameter 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include <yaml-cpp/yaml.h>

#include <cstdint>
#include <string>
#include <utility>

#include "tact/component/module.hpp"
#include "tact/component/param_table.hpp"
#include "tact/core/data/timestamp.hpp"

namespace tact
{

/// 唯一的参数组件。启动时把 YAML 展平进一张表，运行期按键改已有值。
///
/// Module：`Timer<50>`，无业务端口。内部只维护一条
/// `GlobalBus<ParamTable, Topic<"ParamTopic">>`。YAML 增删键不必改 Topic 或结构体声明；
/// 要用新键的 Module 自己 `get`。
///
/// 含换行的 `source` 按 YAML 文本解析，否则当文件路径。路径按原样打开。
/// 框架不绑定任何调试宿主；运行期改值由业务在 `run()` 里调用 `set`。
///
/// 请使用 `tact/tact.hpp`，或在本头之前包含 `tact/trigger/timer.hpp`。
/// 声明在消费者之前，init 先填后绑。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class Parameter : public Module<Parent, Timer<50>>
{
public:
  using Base = Module<Parent, Timer<50>>;
  using typename Base::GlobalAccess;
  using TableHandle = typename GlobalBus<ParamTable, Topic<"ParamTopic">>::ReadWrite;

  TableHandle table;

  /// @param parent 装配根
  /// @param source 配置文件路径，或带换行的 YAML 文本
  Parameter(Parent & parent, std::string source) : Base(parent), source_(std::move(source)) {}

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
    this->InitBus(table);
    table.put(Timestamp{0}, ParamTable::from_yaml(node));
    this->template mark_global_write<ParamTable, Topic<"ParamTopic">>();
  }

  /// 改已有键并发布新快照。键必须已经在表里，类型必须与建表时相同。
  ///
  /// @param key 点号路径
  /// @param value 与当前存储类型相同的新值
  /// @throws std::runtime_error 键不存在或类型改变
  void set(const std::string & key, ParameterValue value)
  {
    ParamTable next = table.value();
    next.set(key, std::move(value));
    table.put(Timestamp{++seq_}, std::move(next));
  }

private:
  /// 诊断时保留 Parameter 角色，即使业务类改名也能识别。
  const char * view_role() const override { return "Parameter"; }

  std::string source_;
  std::int64_t seq_ = 0;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARAMETER_HPP
