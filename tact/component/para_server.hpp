#ifndef TACT_COMPONENT_PARA_SERVER_HPP
#define TACT_COMPONENT_PARA_SERVER_HPP

#include <string>

#include "tact/core/data/timestamp.hpp"
#include "tact/core/plugin/enable_bus.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/component/impl/param_store.hpp"

namespace tact
{

/// 预设参数组件。构造期把 YAML 装进 GlobalBus，其他 Module 只拿 `ReadOnly`。
///
/// 不是 Module：无 Port、无 Trigger、不占线程。`run()` / `spin()` 为空。
/// 必须声明在消费者之前，这样它们构造时 Bus 里已经有值。
///
/// 调用端：
/// `parameter_(this->GlobalAccess::CreateGlobalBus<P, Topic>())`，
/// 热路径 `parameter_.value().field`。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class ParaServer : public Plugin<
                     Parent,
                     layer::Param,
                     enable_bus<ParaServer<Parent>, Global>>
{
  using Base = Plugin<Parent, layer::Param, enable_bus<ParaServer<Parent>, Global>>;

 public:
  /// GlobalBus 能力。`CreateGlobalBus` 必须写 `this->GlobalAccess::`。
  using GlobalAccess = enable_bus<ParaServer<Parent>, Global>;

  /// @param parent 装配根
  explicit ParaServer(Parent & parent) : Base(parent) {}

  /// 从文件载入。只能载入一次。
  ///
  /// @param path 文件路径，按原样打开
  /// @throws std::runtime_error 文件不存在、YAML 语法错误、或已载入过
  void load_file(const std::string & path) { store_.load_file(path); }

  /// 从文本载入。只能载入一次。
  ///
  /// @param text YAML 文本
  /// @param label 错误信息里的来源名
  void load_text(const std::string & text, const std::string & label = "<text>")
  {
    store_.load_text(text, label);
  }

  /// 把 key 对应的子树转成 `P`，写入 `GlobalBus<P, Topic>`（时间戳 0）。
  ///
  /// 空 key 表示整份根节点。`P` 需要 `YAML::convert<P>`。
  ///
  /// @tparam P 参数结构体
  /// @tparam Topic 这份参数的 Topic
  /// @param key 点号路径
  /// @throws std::runtime_error key 缺失、类型不匹配、或尚未载入
  template <typename P, typename Topic>
  void publish(const std::string & key)
  {
    P value = store_.take<P>(key);
    this->GlobalAccess::template CreateGlobalBus<P, Topic>().put(Timestamp{0}, std::move(value));
  }

 private:
  ParamStore store_;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARA_SERVER_HPP
