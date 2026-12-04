#ifndef TACT_COMPONENT_PARA_SERVER_HPP
#define TACT_COMPONENT_PARA_SERVER_HPP

#include <string>

#include "tact/component/initial.hpp"
#include "tact/component/impl/param_store.hpp"

namespace tact
{

/// 预设参数组件。`Initial` 的一种：在 `init()` 里把 YAML 装进 GlobalBus。
///
/// 不是 Module：无 Port、无 Trigger、不占线程。`run()` / `spin()` 为空。
/// 建议声明在消费者之前，init 先填后绑；即使顺序反了，只要 `value()` 发生在
/// `app.init()` 之后也安全。
///
/// 调用端在自己的 `init()` 里：
/// `parameter_ = this->GlobalAccess::CreateGlobalBus<P, Topic>()`，
/// 热路径 `parameter_.value().field`。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class ParaServer : public Initial<Parent>
{
  using Base = Initial<Parent>;

 public:
  /// GlobalBus 能力。`CreateGlobalBus` 必须写 `this->GlobalAccess::`。
  using GlobalAccess = typename Base::GlobalAccess;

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

  /// 把 key 对应的子树转成 `P`，经 `init_memory` 写入 `GlobalBus<P, Topic>`。
  ///
  /// 空 key 表示整份根节点。`P` 需要 `YAML::convert<P>`。派生类在 `init()` 里调。
  ///
  /// @tparam P 参数结构体
  /// @tparam Topic 这份参数的 Topic
  /// @param key 点号路径
  /// @throws std::runtime_error key 缺失、类型不匹配、或尚未载入
  template <typename P, typename Topic>
  void publish(const std::string & key)
  {
    this->template init_memory<P, Topic>(store_.take<P>(key));
  }

 private:
  ParamStore store_;
};

}  // namespace tact

#endif  // TACT_COMPONENT_PARA_SERVER_HPP
