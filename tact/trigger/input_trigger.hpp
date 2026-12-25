#ifndef TACT_TRIGGER_INPUT_TRIGGER_HPP
#define TACT_TRIGGER_INPUT_TRIGGER_HPP

#include <tuple>

#include "tact/core/data/topic.hpp"
#include "tact/core/trigger/triggers.hpp"

namespace tact
{

/// 输入触发。wait 听 DriveTopic 对应 InPort 的 generation。
///
/// 其它 InPort 只作槽读取，不叫醒 run。core 看到 DriveTopic 后把 wait 转到
/// `wait_for_input<DriveTopic>()`。
///
/// @tparam Topic 作为门铃的 InPort Topic
template <typename Topic>
class InputTrigger : public ITrigger
{
 public:
  using DriveTopic = Topic;
};

/// 任意输入触发：任一驱动 InPort 更新即唤醒 `run()`。
template <typename... Topics>
class InputAnyTrigger : public ITrigger
{
  static_assert(sizeof...(Topics) >= 1, "InputAnyTrigger 至少指定一个 Topic");

 public:
  using DriveTopics = std::tuple<Topics...>;
  static constexpr bool wait_all = false;
};

/// 全部输入触发：所有驱动 InPort 都收到新版本后才唤醒 `run()`。
template <typename... Topics>
class InputAllTrigger : public ITrigger
{
  static_assert(sizeof...(Topics) >= 1, "InputAllTrigger 至少指定一个 Topic");

 public:
  using DriveTopics = std::tuple<Topics...>;
  static constexpr bool wait_all = true;
};

/// 公共输入触发。`Listen<"RawFrame">` 等待同名 InPort。
template <FixedString Name>
using Listen = InputTrigger<Topic<Name>>;

/// 公共多输入“任一就绪”触发。`ListenAny<"A", "B">` 等待任意一个同名 InPort 更新。
template <FixedString... Names>
using ListenAny = InputAnyTrigger<Topic<Names>...>;

/// 公共多输入“全部就绪”触发。`ListenAll<"A", "B">` 等待所有同名 InPort 均有新帧。
template <FixedString... Names>
using ListenAll = InputAllTrigger<Topic<Names>...>;

template <typename Topic>
struct input_trigger_impl
{
  using type = InputTrigger<Topic>;
};

template <FixedString Name>
struct input_trigger_impl<Topic<Name>>
{
  using type = Listen<Name>;
};

}  // namespace tact

#endif  // TACT_TRIGGER_INPUT_TRIGGER_HPP
