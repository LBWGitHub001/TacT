#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <typeinfo>

#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicSpin {};

struct FakeApp : tact::Application<>
{};

struct Src : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<int, TopicSpin>>
{
  using Module::Module;
  void run() override { this->Port::template send<TopicSpin>(1); }
};

struct Dst : tact::Module<FakeApp, tact::InputTrigger<TopicSpin>, tact::TypedInPort<int, TopicSpin>>
{
  using Module::Module;
  std::atomic<int> runs{0};
  void run() override { runs.fetch_add(1); }
};

struct ContHost : tact::Module<FakeApp, tact::SelfTrigger>
{
  using Module::Module;
};

struct Cont : tact::Process<ContHost>
{
  using Process::Process;
  std::atomic<int> runs{0};
  void run() override { runs.fetch_add(1); }
};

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

TEST(Spin, OnceWalksModulesInOrder)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  app.init();
  EXPECT_EQ(dst.runs.load(), 0);
  app.spin_once();
  EXPECT_GE(dst.runs.load(), 1);
}

TEST(Spin, ApplicationStartsInputAndStops)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  app.init();
  std::thread spinner([&] { app.spin(); });
  ASSERT_TRUE(wait_for([&] { return dst.runs.load() >= 1; }, std::chrono::milliseconds(500)));
  app.request_stop();
  spinner.join();
  EXPECT_GE(dst.runs.load(), 1);
}

TEST(Spin, ProcessDoesNotRunFromParentSpinOnce)
{
  FakeApp app;
  ContHost host(app);
  Cont cont(host);
  app.init();
  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  EXPECT_EQ(cont.runs.load(), 0);
  app.request_stop();
  spinner.join();
  app.spin_once();
  EXPECT_EQ(cont.runs.load(), 0);
  cont.run();
  EXPECT_EQ(cont.runs.load(), 1);
}

TEST(Spin, InfoHasLayersAndDataflow)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  const std::string readable = app.struct_info();
  const std::string symbol = app.struct_symbol();
  EXPECT_NE(readable.find("Application"), std::string::npos);
  EXPECT_NE(readable.find("Module"), std::string::npos);
  EXPECT_NE(readable.find("SelfTrigger"), std::string::npos);
  EXPECT_NE(readable.find("InputTrigger"), std::string::npos);
  EXPECT_NE(readable.find("Dataflow:"), std::string::npos);
  EXPECT_NE(readable.find("->"), std::string::npos);
  EXPECT_NE(readable.find("TopicSpin"), std::string::npos);
  EXPECT_NE(symbol.find(typeid(TopicSpin).name()), std::string::npos);
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Module\""), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"port\""), std::string::npos);
  EXPECT_NE(view.find("TopicSpin"), std::string::npos);
}

}  // namespace
