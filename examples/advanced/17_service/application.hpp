#ifndef TACT_EXAMPLES_17_SERVICE_APPLICATION_HPP
#define TACT_EXAMPLES_17_SERVICE_APPLICATION_HPP

#include <algorithm>
#include <iostream>
#include "tact/tact.hpp"

namespace lesson_17_service
{
using Host = tact::Application<>;

/// 将曝光请求限制在相机允许的上限内。
struct ExposureServer : tact::Server<Host, int, "ExposureRequest", int, "ExposureReply">
{
  using Server::Server;
  int serve(const int & exposure) override { return std::min(exposure, 80); }
};

/// 一次只保留一个在途请求，下一拍取回回复。
struct Client : tact::Module<Host, tact::Timer<50>, tact::ResponsePort<int, "ExposureRequest">,
                             tact::RequestPort<int, "ExposureReply">>
{
  using Module::Module;
  int limit = 100;
  int replies = 0;
  bool valid = true;
  bool sent = false;
  int applied = -1;
  void run() override
  {
    if (!sent)
    {
      deliver<"ExposureRequest">(replies % 2 == 0 ? 100 : 50);
      sent = true;
    }
    else if (const auto * reply = take<"ExposureReply">())
    {
      applied = *reply;
      valid &= applied == (replies % 2 == 0 ? 80 : 50);
      if (replies % 10 < 2)
      {
        std::cout << "reply=" << replies + 1 << " applied=" << applied << std::endl;
      }
      sent = false;
      if (++replies == limit) this->parent().request_stop();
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
} // namespace lesson_17_service

#endif // TACT_EXAMPLES_17_SERVICE_APPLICATION_HPP
