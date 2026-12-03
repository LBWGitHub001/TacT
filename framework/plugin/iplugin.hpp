#ifndef REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP
#define REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP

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
/// 热路径无虚函数。判定：能作为另一组件的成员被持有，并能按能力被
/// Create*Bus / send / run 使用的是组件；只按 Topic 存一份数据的槽不是。
class IPlugin
{
 public:
  IPlugin() = default;
  IPlugin(const IPlugin &) = delete;
  IPlugin & operator=(const IPlugin &) = delete;

 protected:
  ~IPlugin() = default;
};

}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_PLUGIN_IPLUGIN_HPP
