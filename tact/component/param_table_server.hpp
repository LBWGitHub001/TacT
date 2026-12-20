#ifndef TACT_COMPONENT_PARAM_TABLE_SERVER_HPP
#define TACT_COMPONENT_PARAM_TABLE_SERVER_HPP

#ifndef TACT_WITH_YAML
#error "ParamTableServer 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include <string>
#include <utility>

#include "tact/component/param_table.hpp"
#include "tact/component/parameter.hpp"

namespace tact
{

/// 启动时读一次 YAML，展平为 `ParamTable` 并 publish 到 GlobalBus。
///
/// 不是 Module：无 Port、无 Trigger、不占线程。运行期不重载文件、不增删键。
/// 含换行的 `source` 按 YAML 文本解析；否则当文件路径交给 `YAML::LoadFile`。
/// 路径按原样打开，不拼接工程根。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class ParamTableServer : public Parameter<Parent>
{
public:
  /// @param parent 装配根，声明顺序必须在 ParamTableModule 和消费者之前
  /// @param source 配置文件路径，或带换行的 YAML 文本
  ParamTableServer(Parent & parent, std::string source)
  : Parameter<Parent>(parent), source_(std::move(source))
  {
  }

  /// 载入 YAML、展平并 `publish<ParamTable, ParamTableTopic>`。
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
    table_ = &this->template publish<ParamTable, ParamTableTopic>(ParamTable::from_yaml(node));
  }

  /// @return 已发布的参数表总线
  GlobalBus<ParamTable, ParamTableTopic> & table() { return *table_; }

  /// @return 已发布的参数表总线
  const GlobalBus<ParamTable, ParamTableTopic> & table() const { return *table_; }

private:
  std::string source_;
  GlobalBus<ParamTable, ParamTableTopic> * table_ = nullptr;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARAM_TABLE_SERVER_HPP
