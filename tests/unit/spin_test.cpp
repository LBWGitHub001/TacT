#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <typeinfo>

#include "framework/module/module.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicSpin {};

struct FakeApp : refactor::Application<>
{};

struct Src : refactor::Module<FakeApp, refactor::SelfTrigger, refactor::OutPort<int, TopicSpin>>
{
  using Module::Module;
  void run() override { this->template send<TopicSpin>(1); }
};

struct Dst : refactor::Module<FakeApp, refactor::InputTrigger, refactor::InPort<int, TopicSpin>>
{
  using Module::Module;
  std::atomic<int> runs{0};
  void run() override { runs.fetch_add(1); }
};

struct Cont : refactor::Module<FakeApp, refactor::ContinuationTrigger>
{
  using Module::Module;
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
  EXPECT_EQ(dst.runs.load(), 0);
  app.spin_once();
  EXPECT_GE(dst.runs.load(), 1);
}

TEST(Spin, ApplicationStartsInputAndStops)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  std::thread spinner([&] { app.spin(); });
  ASSERT_TRUE(wait_for([&] { return dst.runs.load() >= 1; }, std::chrono::milliseconds(500)));
  app.request_stop();
  spinner.join();
  EXPECT_GE(dst.runs.load(), 1);
}

TEST(Spin, ContinuationDoesNotOwnThread)
{
  FakeApp app;
  Cont cont(app);
  EXPECT_FALSE(cont.owns_thread());
  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  EXPECT_EQ(cont.runs.load(), 0);
  app.request_stop();
  spinner.join();
  app.spin_once();
  EXPECT_EQ(cont.runs.load(), 1);
}

TEST(Spin, InfoHasLayersAndDataflow)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  const std::string text = app.info();
  EXPECT_NE(text.find("Application"), std::string::npos);
  EXPECT_NE(text.find("Module"), std::string::npos);
  EXPECT_NE(text.find("SelfTrigger"), std::string::npos);
  EXPECT_NE(text.find("InputTrigger"), std::string::npos);
  EXPECT_NE(text.find("Dataflow:"), std::string::npos);
  EXPECT_NE(text.find("->"), std::string::npos);
  EXPECT_NE(text.find(typeid(TopicSpin).name()), std::string::npos);
}

}  // namespace
