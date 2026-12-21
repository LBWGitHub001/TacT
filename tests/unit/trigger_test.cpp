#include <atomic>
#include <chrono>
#include <ratio>
#include <thread>
#include <type_traits>

#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "tact/trigger/timer.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicIn {};
struct TopicAux {};
struct Payload
{
  int v = 0;
};

struct FakeApp : tact::Application<>
{};

struct Src : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<Payload, TopicIn>>
{
  using Module::Module;
};

struct Dst : tact::Module<FakeApp, tact::InputTrigger<TopicIn>, tact::TypedInPort<Payload, TopicIn>>
{
  using Module::Module;
  void run() {}
};

struct Sig : tact::Module<FakeApp, tact::Signal>
{
  using Module::Module;
  void run() {}
};

struct Self : tact::Module<FakeApp, tact::SelfTrigger>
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

TEST(Trigger, DriveTopicIgnoresOtherInPort)
{
  struct AuxSrc : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<int, TopicAux>>
  {
    using Module::Module;
  };
  struct DualDst : tact::Module<
                     FakeApp,
                     tact::InputTrigger<TopicIn>,
                     tact::TypedInPort<Payload, TopicIn>,
                     tact::TypedInPort<int, TopicAux>>
  {
    using Module::Module;
    void run() {}
  };

  FakeApp app;
  Src src(app);
  AuxSrc aux(app);
  DualDst dst(app);
  std::thread prod([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    aux.send<TopicAux>(7);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    src.send<TopicIn>(Payload{1});
  });
  dst.wait();
  prod.join();
  ASSERT_NE(dst.get<TopicIn>(), nullptr);
  EXPECT_EQ(dst.get<TopicIn>()->v, 1);
  ASSERT_NE(dst.get<TopicAux>(), nullptr);
  EXPECT_EQ(*dst.get<TopicAux>(), 7);
  EXPECT_EQ(dst.input_generation(), 1u);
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
  struct Tick : tact::Module<FakeApp, tact::Timer<5>>
  {
    using Module::Module;
    void run() {}
  };
  struct TickMs : tact::Module<FakeApp, tact::Timer<20, std::chrono::milliseconds>>
  {
    using Module::Module;
    void run() {}
  };

  static_assert(std::is_base_of_v<tact::Timer<5>, Tick>, "");
  FakeApp app;
  Tick tick(app);
  TickMs tick_ms(app);
  EXPECT_EQ(tick.Trigger::period(), std::chrono::milliseconds{5});
  EXPECT_EQ(tick_ms.Trigger::period(), std::chrono::milliseconds{20});
  EXPECT_EQ(
    (tact::Timer<1, std::chrono::seconds>::period()), std::chrono::seconds{1});
}

TEST(Trigger, TimerWaitWakesOnRequestStop)
{
  struct Tick : tact::Module<FakeApp, tact::Timer<5, std::ratio<1>>>
  {
    using Module::Module;
    void run() {}
  };

  FakeApp app;
  Tick tick(app);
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
  struct Src : tact::Module<
                 FakeApp,
                 tact::Timer<5>,
                 tact::TypedOutPort<int, TopicTick>>
  {
    using Module::Module;
    int n = 0;
    void run() override { this->Port::template send<TopicTick>(int{++n}); }
  };
  struct Dst : tact::Module<FakeApp, tact::InputTrigger<TopicTick>, tact::TypedInPort<int, TopicTick>>
  {
    using Module::Module;
    std::atomic<int> runs{0};
    void run() override { runs.fetch_add(1); }
  };

  FakeApp app;
  Src src(app);
  Dst dst(app);
  app.init();
  std::thread spinner([&] { app.spin(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
  while (dst.runs.load() < 1 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  app.request_stop();
  spinner.join();
  EXPECT_GE(dst.runs.load(), 1);
}

TEST(Trigger, ProcessRunsOnCallerThread)
{
  struct Up : tact::Module<FakeApp, tact::SelfTrigger>
  {
    using Module::Module;
    std::thread::id id{};
    void run() { id = std::this_thread::get_id(); }
  };
  struct Down : tact::Process<Up>
  {
    using Process::Process;
    std::thread::id id{};
    void run() override { id = std::this_thread::get_id(); }
  };

  FakeApp app;
  Up a(app);
  Down b(a);
  a.run();
  b.run();
  EXPECT_EQ(a.id, b.id);
  EXPECT_EQ(a.id, std::this_thread::get_id());
}

}  // namespace
