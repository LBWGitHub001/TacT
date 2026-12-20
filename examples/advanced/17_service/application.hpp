#ifndef TACT_EXAMPLES_17_SERVICE_APPLICATION_HPP
#define TACT_EXAMPLES_17_SERVICE_APPLICATION_HPP

#include <algorithm>

#include "tact/tact.hpp"

namespace lesson_17_service
{
using Host = tact::Application<>;

using Request = tact::Topic<"ExposureRequest">;
using Reply = tact::Topic<"ExposureReply">;
/// 将曝光请求限制在相机允许的上限内。
struct ExposureServer : tact::Server<Host, int, Request, int, Reply>
{
  using Server::Server;
  int serve(const int & exposure) override { return std::min(exposure, 80); }
};

/// 一次只保留一个在途请求，下一拍取回回复。
struct Client : tact::Module<Host, tact::Timer<5>, tact::ResponsePort<int, Request>,
                             tact::RequestPort<int, Reply>>
{
  using Module::Module;
  bool sent = false;
  int applied = -1;
  void run() override
  {
    if (!sent) {
      this->Port::deliver<Request>(100);
      sent = true;
    } else if (const auto * reply = this->Port::take<Reply>()) {
      applied = *reply;
      this->parent().request_stop();
    }
  }
};

/// 通过可靠端口回传相机实际采用的曝光值。
struct Application : Host
{
  Client client{*this};
  ExposureServer server{*this};
};

static_assert(tact::check_application<Client, ExposureServer>());
}  // namespace lesson_17_service

#endif  // TACT_EXAMPLES_17_SERVICE_APPLICATION_HPP
