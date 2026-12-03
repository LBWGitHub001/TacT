#include <atomic>
#include <chrono>
#include <thread>
#include <type_traits>

#include "framework/module/module.hpp"
#include "framework/trigger/timer.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicIn {};
struct Payload
{
  int v = 0;
};

struct FakeApp : refactor::Application<>
{};

struct Src : refactor::Module<FakeApp, refactor::SelfTrigger, refactor::OutPort<Payload, TopicIn>>
{
  using Module::Module;
};

struct Dst : refactor::Module<FakeApp, refactor::InputTrigger, refactor::InPort<Payload, TopicIn>>
{
  using Module::Module;
  void run() {}
};

struct Sig : refactor::Module<FakeApp, refactor::SignalTrigger>
{
  using Module::Module;
  void run() {}
};

struct Self : refactor::Module<FakeApp, refactor::SelfTrigger>
{
  using Module::Module;
  void run() {}
};

TEST(Trigger, InputWaitWakesOnSend)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  std::thread prod([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    src.send<TopicIn>(Payload{42});
  });
  dst.wait();
  prod.join();
  ASSERT_NE(dst.get<TopicIn>(), nullptr);
  EXPECT_EQ(dst.get<TopicIn>()->v, 42);
  EXPECT_EQ(dst.input_generation(), 1u);
}

TEST(Trigger, InputWaitAfterSendReturnsImmediately)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  src.send<TopicIn>(Payload{9});
  dst.wait();
  ASSERT_NE(dst.get<TopicIn>(), nullptr);
  EXPECT_EQ(dst.get<TopicIn>()->v, 9);
}

TEST(Trigger, SignalWaitWakesOnNotify)
{
  FakeApp app;
  Sig sig(app);
  std::thread prod([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    sig.notify();
  });
  sig.wait();
  prod.join();
  EXPECT_TRUE(sig.notified());
}

TEST(Trigger, RequestStopUnblocksInputWait)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  std::thread stopper([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    dst.request_stop();
  });
  dst.wait();
  stopper.join();
  EXPECT_TRUE(dst.stopped());
}

TEST(Trigger, RequestStopUnblocksSignalWait)
{
  FakeApp app;
  Sig sig(app);
  std::thread stopper([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    sig.request_stop();
  });
  sig.wait();
  stopper.join();
  EXPECT_TRUE(sig.stopped());
}

TEST(Trigger, SelfWaitReturnsImmediately)
{
  FakeApp app;
  Self self(app);
  self.wait();
  SUCCEED();
}

TEST(Trigger, TimerIsAcceptedAsModuleTrig)
{
  struct Tick : refactor::Module<FakeApp, refactor::Timer<std::chrono::milliseconds>>
  {
    using Module::Module;
    void run() {}
  };

  static_assert(
    std::is_base_of_v<refactor::Timer<std::chrono::milliseconds>, Tick>, "");
  FakeApp app;
  Tick tick(app);
  tick.set_period(std::chrono::milliseconds{5});
  EXPECT_EQ(tick.period(), std::chrono::milliseconds{5});
}

TEST(Trigger, TimerWaitWakesOnRequestStop)
{
  struct Tick : refactor::Module<FakeApp, refactor::Timer<std::chrono::milliseconds>>
  {
    using Module::Module;
    void run() {}
  };

  FakeApp app;
  Tick tick(app);
  tick.set_period(std::chrono::seconds{5});
  std::thread stopper([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    tick.request_stop();
  });
  tick.wait();
  stopper.join();
  EXPECT_TRUE(tick.stopped());
}

TEST(Trigger, TimerSpinDeliversToInput)
{
  struct TopicTick {};
  struct Src : refactor::Module<
                 FakeApp,
                 refactor::Timer<std::chrono::milliseconds>,
                 refactor::OutPort<int, TopicTick>>
  {
    using Module::Module;
    int n = 0;
    void run() override { this->template send<TopicTick>(++n); }
  };
  struct Dst : refactor::Module<FakeApp, refactor::InputTrigger, refactor::InPort<int, TopicTick>>
  {
    using Module::Module;
    std::atomic<int> runs{0};
    void run() override { runs.fetch_add(1); }
  };

  FakeApp app;
  Src src(app);
  Dst dst(app);
  src.set_period(std::chrono::milliseconds{5});
  std::thread spinner([&] { app.spin(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
  while (dst.runs.load() < 1 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  app.request_stop();
  spinner.join();
  EXPECT_GE(dst.runs.load(), 1);
}

TEST(Trigger, ContinuationRunsOnSameThread)
{
  struct Up : refactor::Module<FakeApp, refactor::SelfTrigger>
  {
    using Module::Module;
    std::thread::id id{};
    void run() { id = std::this_thread::get_id(); }
  };
  struct Down : refactor::Module<FakeApp, refactor::ContinuationTrigger>
  {
    using Module::Module;
    std::thread::id id{};
    void run() { id = std::this_thread::get_id(); }
  };

  FakeApp app;
  Up a(app);
  Down b(app);
  a.run();
  b.run();
  EXPECT_EQ(a.id, b.id);
  EXPECT_EQ(a.id, std::this_thread::get_id());
}

}  // namespace
