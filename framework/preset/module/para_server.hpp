#ifndef TACT_PRESET_MODULE_PARA_SERVER_HPP
#define TACT_PRESET_MODULE_PARA_SERVER_HPP

#include <string>

#include "framework/core/data/timestamp.hpp"
#include "framework/preset/module/module.hpp"
#include "framework/preset/memory/memory.hpp"
#include "framework/preset/module/param_store.hpp"

namespace tact
{

/// 预设参数 Module。构造期把 YAML 装进 GlobalBus，其他 Module 只拿 `ReadOnly`。
///
/// 无 Port。`run()` 为空，也不占线程：参数只在构造期发布一次。
/// 必须声明在消费者 Module 之前，这样它们构造时 Bus 里已经有值。
///
/// 调用端：
/// `parameter_(this->GlobalAccess::CreateGlobalBus<P, Topic>())`，
/// 热路径 `parameter_.value().field`。
///
/// @tparam Parent 通常是 Application
template <typename Parent>
class ParaServer : public Module<Parent, SelfTrigger>
{
 public:
  using Base = Module<Parent, SelfTrigger>;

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

  /// 参数已在构造期发布，这里无事可做。
  void run() override {}

  /// 不空转。`Application::spin()` 也不会给它开线程。
  void spin() override {}

 protected:
  /// 参数 Module 不占内核线程。
  bool owns_thread() const override { return false; }

 private:
  ParamStore store_;
};

}  // namespace tact

#endif  // TACT_PRESET_MODULE_PARA_SERVER_HPP
