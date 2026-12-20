#ifndef TACT_EXAMPLES_SERVER_APP_APPLICATION_HPP
#define TACT_EXAMPLES_SERVER_APP_APPLICATION_HPP

#include "module/caller_module.hpp"
#include "module/echo_server.hpp"
#include "tact/tact.hpp"

namespace server_app
{

/// Caller 发请求，EchoServer 可靠交付回复。两条线都是 Request / Response。
struct Application : tact::Application<>
{
  EchoServer server;
  CallerModule caller;

  Application();
};

static_assert(
  tact::check_application<EchoServer, CallerModule>(), "server_app 端口必须 1-1");

}  // namespace server_app

#endif  // TACT_EXAMPLES_SERVER_APP_APPLICATION_HPP
