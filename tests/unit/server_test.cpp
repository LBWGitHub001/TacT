#include <atomic>
#include <chrono>
#include <thread>

#include "tact/component/server.hpp"
#include "tact/port/ports.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "tact/trigger/timer.hpp"
#include "gtest/gtest.h"

namespace
{

struct Req
{};
struct Resp
{};

struct App : tact::Application<>
{};

struct Echo : tact::Server<App, int, Req, int, Resp>
{
  using Server::Server;
  int serve(const int & x) override { return x + 10; }
};

struct Caller : tact::Module<
                  App,
                  tact::Timer<1>,
                  tact::ResponsePort<int, Req>,
                  tact::RequestPort<int, Resp>>
{
  using Module::Module;
  std::atomic<int> last{-1};
  int sent = 0;

  void run() override
  {
    if (const int * r = this->Port::take<Resp>()) {
      last = *r;
    }
    if (sent < 3) {
      this->Port::deliver<Req>(int{sent});
      ++sent;
    }
  }
};

TEST(Server, RoundTripOnTwoThreads)
{
  App app;
  Echo server(app);
  Caller caller(app);
  app.init();
  std::thread th([&] { app.spin(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
  while (caller.last != 12 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  app.request_stop();
  th.join();
  EXPECT_EQ(caller.last.load(), 12);
  EXPECT_EQ(caller.sent, 3);
}

TEST(Server, StopUnblocksDeliver)
{
  App app;
  Echo server(app);
  struct Sender : tact::Module<App, tact::SelfTrigger, tact::ResponsePort<int, Req>>
  {
    using Module::Module;
  };
  Sender sender(app);
  std::atomic<bool> returned{false};
  std::thread th([&] {
    sender.deliver<Req>(1);
    returned.store(true);
  });
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  EXPECT_FALSE(returned.load());
  app.request_stop();
  th.join();
  EXPECT_TRUE(returned.load());
}

}  // namespace
