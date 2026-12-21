#ifndef TACT_TRIGGER_INPUT_TRIGGER_HPP
#define TACT_TRIGGER_INPUT_TRIGGER_HPP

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

/// 公共输入触发。`Listen<"RawFrame">` 等待同名 InPort。
template <FixedString Name>
using Listen = InputTrigger<Topic<Name>>;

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
