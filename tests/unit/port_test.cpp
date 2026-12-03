#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

#include "framework/module/module.hpp"
#include "framework/port/ports.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicA {};
struct TopicB {};

struct FakeApp : refactor::Application<>
{};

struct OutA : refactor::Module<FakeApp, refactor::SelfTrigger, refactor::OutPort<int, TopicA>>
{
  using Module::Module;
};

struct InA : refactor::Module<FakeApp, refactor::InputTrigger, refactor::InPort<int, TopicA>>
{
  using Module::Module;
  void run() {}
};

struct OutB : refactor::Module<FakeApp, refactor::SelfTrigger, refactor::OutPort<int, TopicB>>
{
  using Module::Module;
};

struct InB : refactor::Module<FakeApp, refactor::InputTrigger, refactor::InPort<int, TopicB>>
{
  using Module::Module;
  void run() {}
};

TEST(Port, OneToOneAutoBind)
{
  FakeApp app;
  OutA out(app);
  InA in(app);
  EXPECT_EQ(in.get<TopicA>(), nullptr);
  out.send<TopicA>(7);
  ASSERT_NE(in.get<TopicA>(), nullptr);
  EXPECT_EQ(*in.get<TopicA>(), 7);
  EXPECT_EQ(in.input_generation(), 1u);
  out.send<TopicA>(8);
  EXPECT_EQ(*in.get<TopicA>(), 8);
  EXPECT_EQ(in.input_generation(), 2u);
}

TEST(Port, OverwriteKeepsLatest)
{
  FakeApp app;
  OutA out(app);
  InA in(app);
  out.send<TopicA>(1);
  out.send<TopicA>(2);
  out.send<TopicA>(3);
  ASSERT_NE(in.get<TopicA>(), nullptr);
  EXPECT_EQ(*in.get<TopicA>(), 3);
  EXPECT_EQ(in.input_generation(), 3u);
}

TEST(Port, GetEmptyWhenUnpaired)
{
  FakeApp app;
  InA in(app);
  EXPECT_EQ(in.get<TopicA>(), nullptr);
}

TEST(Port, InThenOutStillBinds)
{
  FakeApp app;
  InA in(app);
  EXPECT_EQ(in.get<TopicA>(), nullptr);
  OutA out(app);
  out.send<TopicA>(3);
  ASSERT_NE(in.get<TopicA>(), nullptr);
  EXPECT_EQ(*in.get<TopicA>(), 3);
}

TEST(Port, TwoTopicsDoNotMix)
{
  FakeApp app;
  OutA out_a(app);
  InA in_a(app);
  OutB out_b(app);
  InB in_b(app);
  out_a.send<TopicA>(1);
  out_b.send<TopicB>(2);
  EXPECT_EQ(*in_a.get<TopicA>(), 1);
  EXPECT_EQ(*in_b.get<TopicB>(), 2);
}

TEST(Port, DuplicateOutThrows)
{
  FakeApp app;
  OutA out(app);
  EXPECT_THROW((OutA{app}), std::logic_error);
}

TEST(Port, DuplicateInThrows)
{
  FakeApp app;
  InA in(app);
  EXPECT_THROW((InA{app}), std::logic_error);
}

TEST(Port, DestroyUnregisters)
{
  FakeApp app;
  {
    OutA out(app);
    InA in(app);
    out.send<TopicA>(1);
  }
  OutA out2(app);
  InA in2(app);
  out2.send<TopicA>(9);
  EXPECT_EQ(*in2.get<TopicA>(), 9);
}

TEST(Port, TwoApplicationsDoNotShareWires)
{
  FakeApp a;
  FakeApp b;
  OutA out_a(a);
  InA in_a(a);
  OutA out_b(b);
  InA in_b(b);
  out_a.send<TopicA>(1);
  out_b.send<TopicA>(2);
  EXPECT_EQ(*in_a.get<TopicA>(), 1);
  EXPECT_EQ(*in_b.get<TopicA>(), 2);
}

TEST(Port, NakedPortsDoNotBind)
{
  refactor::OutPort<int, TopicA> out;
  refactor::InPort<int, TopicA> in;
  out.send(7);
  EXPECT_EQ(in.get(), nullptr);
}

TEST(Port, UnpairedWaitUntilWakesOnStop)
{
  FakeApp app;
  InA in(app);
  std::atomic<bool> waiting{false};
  std::atomic<bool> returned{false};
  std::thread waiter([&] {
    waiting.store(true);
    in.wait_until(0);
    returned.store(true);
  });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
  while (!waiting.load() && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_TRUE(waiting.load());
  EXPECT_FALSE(returned.load());
  in.stop_wait();
  waiter.join();
  EXPECT_TRUE(returned.load());
}

TEST(Port, SameTopicDifferentTypeThrows)
{
  struct OutDouble : refactor::Module<
                       FakeApp,
                       refactor::SelfTrigger,
                       refactor::OutPort<double, TopicA>>
  {
    using Module::Module;
  };

  FakeApp app;
  OutA out_int(app);
  EXPECT_THROW((OutDouble{app}), std::logic_error);
}

}  // namespace
