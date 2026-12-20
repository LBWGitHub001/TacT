#include "echo_server.hpp"

#include "application.hpp"

namespace server_app
{

Reply EchoServer::serve(const Query & req)
{
  return Reply{req.n, req.n * 2};
}

}  // namespace server_app
