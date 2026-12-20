#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <type_traits>

#include "application.hpp"
#include "gtest/gtest.h"

namespace
{

bool wait_for(const std::function<bool()> & cond, std::chrono::milliseconds timeout)
{
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (std::chrono::steady_clock::now() < deadline) {
    if (cond()) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return cond();
}

}  // namespace

TEST(ServerApp, CallerGetsDoubledReplies)
{
  static_assert(std::is_base_of_v<tact::enable_thread, server_app::EchoServer>, "");
  static_assert(std::is_base_of_v<tact::enable_thread, server_app::CallerModule>, "");

  server_app::Application app;
  app.init();
  std::thread spinner([&] { app.spin(); });
  ASSERT_TRUE(wait_for(
    [&] { return app.caller.count.load() >= server_app::kQueryCount; },
    std::chrono::milliseconds(500)));
  app.request_stop();
  spinner.join();
  EXPECT_EQ(app.caller.count.load(), server_app::kQueryCount);
  EXPECT_EQ(app.caller.last_n.load(), server_app::kQueryCount - 1);
  EXPECT_EQ(app.caller.last_value.load(), (server_app::kQueryCount - 1) * 2);
}

TEST(ServerApp, ViewShowsServerAndReliablePorts)
{
  server_app::Application app;
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"role\": \"Server\""), std::string::npos);
  EXPECT_NE(view.find("\"name\": \"server_app::EchoServer\""), std::string::npos);
  EXPECT_NE(view.find("DoubleRequest"), std::string::npos);
  EXPECT_NE(view.find("DoubleResponse"), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"port\""), std::string::npos);
}
