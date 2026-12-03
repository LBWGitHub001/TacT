#ifndef REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP

#include <algorithm>
#include <vector>

namespace refactor
{

/// 组件：可独立构造、可被上一层包含的装配单位。
///
/// 类型上即本基类（经 Plugin<Parent, Layer, 能力...>）。行为完全由打开的
/// 能力决定；未打开的能力在该类型上不存在。
///
/// - 是组件：App、Module、Stage（同一类事物的不同层级）。
/// - 不是组件：Port、Trigger、Memory、Bus、Wire、Highest（能力、实现细节或哨兵）。
/// - 链条：Highest（无实例）→ Application → Module → Stage。
/// - 能力：enable_port / enable_trigger / enable_memory<Global|Local> /
///   enable_bus<Derived, Global|Local> / enable_wire。能力函数只在对应
///   enable_* 上。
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
 public:
  IPlugin() = default;
  IPlugin(const IPlugin &) = delete;
  IPlugin & operator=(const IPlugin &) = delete;

  /// 多态析构。子组件必须先于父销毁并从 `children_` 摘掉。
  virtual ~IPlugin() = default;

  /// 把子组件挂到本节点。Plugin 构造时调用。用户不要调。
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

  /// @return 直接子组件，登记顺序即成员构造顺序
  const std::vector<IPlugin *> & children() const { return children_; }

  /// @return 直接上层；链顶 Application 为空
  IPlugin * parent_plugin() { return parent_plugin_; }

  /// @return 直接上层；链顶 Application 为空
  const IPlugin * parent_plugin() const { return parent_plugin_; }

 private:
  IPlugin * parent_plugin_ = nullptr;
  std::vector<IPlugin *> children_;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP
