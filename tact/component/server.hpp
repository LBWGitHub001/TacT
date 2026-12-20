#ifndef TACT_COMPONENT_SERVER_HPP
#define TACT_COMPONENT_SERVER_HPP

#include <type_traits>

#include "tact/component/module.hpp"
#include "tact/core/trigger/triggers.hpp"
#include "tact/port/request_port.hpp"
#include "tact/port/response_port.hpp"

namespace tact
{
namespace server_detail
{

template <typename Impl, typename = void>
struct has_trigger_type : std::false_type
{};

template <typename Impl>
struct has_trigger_type<Impl, std::void_t<typename Impl::type>> : std::true_type
{};

template <typename Topic, typename = void>
struct trigger_or_self
{
  using type = SelfTrigger;
};

template <typename Topic>
struct trigger_or_self<Topic, std::void_t<typename server_trigger_impl<Topic>::type>>
{
  using type = typename server_trigger_impl<Topic>::type;
};

}  // namespace server_detail

/// 请求-应答组件。听 RequestPort，自动 `serve`，把结果 deliver 到 ResponsePort。
///
/// 仍是 Module。`app.spin()` 会给它开线程。用户只写 `serve`。
/// 翻译单元须见到 `tact/trigger/input_trigger.hpp`（`tact/tact.hpp` 已带上）。
///
/// @tparam Parent 上层（通常是 Application）
/// @tparam Request 请求载荷
/// @tparam ReqTopic 请求线 Topic
/// @tparam Response 回复载荷
/// @tparam RespTopic 回复线 Topic
template <
  typename Parent,
  typename Request,
  typename ReqTopic,
  typename Response,
  typename RespTopic>
class Server : public Module<
                 Parent,
                 typename server_detail::trigger_or_self<ReqTopic>::type,
                 RequestPort<Request, ReqTopic>,
                 ResponsePort<Response, RespTopic>>
{
  static_assert(
    server_detail::has_trigger_type<server_trigger_impl<ReqTopic>>::value,
    "缺 Trigger 实现：请 include tact/trigger/input_trigger.hpp");

  using Base = Module<
    Parent,
    typename server_detail::trigger_or_self<ReqTopic>::type,
    RequestPort<Request, ReqTopic>,
    ResponsePort<Response, RespTopic>>;

 public:
  using typename Base::Port;
  using Base::Base;

  void run() final
  {
    const Request * req = this->Port::template take<ReqTopic>();
    if (req == nullptr) {
      return;
    }
    this->Port::template deliver<RespTopic>(serve(*req));
  }

  /// 处理一次请求。
  /// @param req 已 take 的请求
  /// @return 写入 ResponsePort 的回复
  virtual Response serve(const Request & req) = 0;

 private:
  /// 诊断时保留 Server 角色，即使业务类改名也能识别。
  const char * view_role() const override { return "Server"; }
};

}  // namespace tact

#endif  // TACT_COMPONENT_SERVER_HPP
