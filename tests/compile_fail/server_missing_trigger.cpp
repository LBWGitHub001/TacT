#include "tact/component/server.hpp"

struct Req
{};
struct Resp
{};

struct Dummy : tact::Application<>
{};

struct S : tact::Server<Dummy, int, Req, int, Resp>
{
  using Server::Server;
  int serve(const int & x) override { return x; }
};

int main()
{
  Dummy app;
  S server(app);
  (void)server;
}
