#ifndef TACT_EXAMPLES_LEARN_LAB_D_SERVICE_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_D_SERVICE_APPLICATION_HPP

#include <algorithm>
#include <iostream>
#include "tact/tact.hpp"

namespace learn_lab_d_service
{
using Host = tact::Application<>;

struct ExposureServer : tact::Server<Host, int, "ExposureRequest", int, "ExposureReply">
{
  using Server::Server;
  int serve(const int & exposure) override { return std::min(exposure, 80); }
};

struct Client : tact::Module<Host, tact::Timer<50>, tact::ResponsePort<int, "ExposureRequest">,
                             tact::RequestPort<int, "ExposureReply">>
{
  using Module::Module;
  int limit = 20;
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
      std::cout << "applied=" << applied << std::endl;
      sent = false;
      if (++replies == limit) this->parent().request_stop();
    }
  }
};

using Application = tact::Application<Client, ExposureServer>;
}  // namespace learn_lab_d_service
#endif
