#ifndef TACT_COMPONENT_SERVER_HPP
#define TACT_COMPONENT_SERVER_HPP

#include <type_traits>

#include "tact/component/module.hpp"
#include "tact/core/data/topic.hpp"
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

template <typename TopicTag, typename = void>
struct trigger_or_self
{
  using type = SelfTrigger;
};

template <typename TopicTag>
struct trigger_or_self<TopicTag, std::void_t<typename server_trigger_impl<TopicTag>::type>>
{
  using type = typename server_trigger_impl<TopicTag>::type;
};

}  // namespace server_detail

/// 请求-应答组件。听 RequestPort，自动 `serve`，把结果 deliver 到 ResponsePort。
///
/// 翻译单元须见到 `tact/trigger/input_trigger.hpp`（`tact/tact.hpp` 已带上）。
template <
  typename Parent,
  typename Request,
  FixedString ReqName,
  typename Response,
  FixedString RespName>
class Server : public Module<
                 Parent,
                 typename server_detail::trigger_or_self<Topic<ReqName>>::type,
                 RequestPort<Request, ReqName>,
                 ResponsePort<Response, RespName>>
{
  static_assert(
    server_detail::has_trigger_type<server_trigger_impl<Topic<ReqName>>>::value,
    "缺 Trigger 实现：请 include tact/trigger/input_trigger.hpp");

  using Base = Module<
    Parent,
    typename server_detail::trigger_or_self<Topic<ReqName>>::type,
    RequestPort<Request, ReqName>,
    ResponsePort<Response, RespName>>;

 public:
  using typename Base::Port;
  using Base::Base;

  void run() final
  {
    const Request * req = this->template take<ReqName>();
    if (req == nullptr) {
      return;
    }
    this->template deliver<RespName>(serve(*req));
  }

  virtual Response serve(const Request & req) = 0;

 private:
  const char * view_role() const override { return "Server"; }
};

}  // namespace tact

#endif  // TACT_COMPONENT_SERVER_HPP
