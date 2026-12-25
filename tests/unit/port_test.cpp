#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>

#include "tact/component/module.hpp"
#include "tact/port/ports.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicA {};
struct TopicB {};

struct FakeApp : tact::Application<>
{};

struct OutA : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<int, TopicA>>
{
  using Module::Module;
};

struct InA : tact::Module<FakeApp, tact::InputTrigger<TopicA>, tact::TypedInPort<int, TopicA>>
{
  using Module::Module;
  void run() {}
};

struct OutB : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<int, TopicB>>
{
  using Module::Module;
};

struct InB : tact::Module<FakeApp, tact::InputTrigger<TopicB>, tact::TypedInPort<int, TopicB>>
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
  tact::TypedOutPort<int, TopicA> out;
  tact::TypedInPort<int, TopicA> in;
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
    in.wait();
    returned.store(true);
  });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
  while (!waiting.load() && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_TRUE(waiting.load());
  EXPECT_FALSE(returned.load());
  in.request_stop();
  waiter.join();
  EXPECT_TRUE(returned.load());
}

TEST(Port, SameTopicDifferentTypeThrows)
{
  struct OutDouble : tact::Module<
                       FakeApp,
                       tact::SelfTrigger,
                       tact::TypedOutPort<double, TopicA>>
  {
    using Module::Module;
  };

  FakeApp app;
  OutA out_int(app);
  EXPECT_THROW((OutDouble{app}), std::logic_error);
}

struct RespA : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedResponsePort<int, TopicA>>
{
  using Module::Module;
};

struct ReqA : tact::Module<FakeApp, tact::InputTrigger<TopicA>, tact::TypedRequestPort<int, TopicA>>
{
  using Module::Module;
  void run() {}
};

TEST(Port, DeliverWaitsUntilTake)
{
  FakeApp app;
  RespA out(app);
  ReqA in(app);
  std::atomic<bool> delivered{false};
  std::thread th([&] {
    out.deliver<TopicA>(9);
    delivered.store(true);
  });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(80);
  while (!delivered.load() && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_FALSE(delivered.load());
  const int * got = in.take<TopicA>();
  ASSERT_NE(got, nullptr);
  EXPECT_EQ(*got, 9);
  th.join();
  EXPECT_TRUE(delivered.load());
}

TEST(Port, SendDoesNotBlock)
{
  FakeApp app;
  OutA out(app);
  InA in(app);
  out.send<TopicA>(1);
  out.send<TopicA>(2);
  EXPECT_EQ(*in.get<TopicA>(), 2);
}

TEST(Port, DeliverStopUnblocks)
{
  FakeApp app;
  RespA out(app);
  ReqA in(app);
  std::atomic<bool> returned{false};
  std::thread th([&] {
    out.deliver<TopicA>(1);
    returned.store(true);
  });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(80);
  while (std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_FALSE(returned.load());
  in.request_stop();
  th.join();
  EXPECT_TRUE(returned.load());
}

TEST(Port, ApplicationInitRejectsMissingPeer)
{
  static_assert(tact::check_application<OutA>());

  // 默认流式 OutPort 允许无订阅者：启动不抛错并输出 TACT-W1011。
  {
    FakeApp app;
    OutA out(app);
    EXPECT_FALSE(out.has_subscriber<TopicA>());
#if !defined(TACT_DIAGNOSTICS_OFF) && !defined(TACT_DIAGNOSTICS_STRICT)
    testing::internal::CaptureStderr();
    EXPECT_NO_THROW(app.init());
    EXPECT_NE(testing::internal::GetCapturedStderr().find("TACT-W1011"), std::string::npos);
#elif defined(TACT_DIAGNOSTICS_STRICT)
    EXPECT_THROW(app.init(), std::logic_error);
#else
    EXPECT_NO_THROW(app.init());
#endif
    {
      InA in(app);
      EXPECT_TRUE(out.has_subscriber<TopicA>());
    }
    EXPECT_FALSE(out.has_subscriber<TopicA>());
  }

  // StrictOutPort 缺少订阅者：启动期硬错误 TACT-E1002。
  {
    struct StrictOutA : tact::Module<
                          FakeApp,
                          tact::SelfTrigger,
                          tact::TypedStrictOutPort<int, TopicA>>
    {
      using Module::Module;
    };
    static_assert(tact::check_application<StrictOutA, InA>());

    FakeApp app;
    StrictOutA out(app);
    EXPECT_THROW(
      {
        try {
          app.init();
        } catch (const std::logic_error & e) {
          EXPECT_NE(std::string(e.what()).find("TACT-E1002"), std::string::npos);
          throw;
        }
      },
      std::logic_error);
    InA in(app);
    EXPECT_TRUE(out.has_subscriber<TopicA>());
    EXPECT_NO_THROW(app.init());
    out.send<TopicA>(42);
    ASSERT_NE(in.get<TopicA>(), nullptr);
    EXPECT_EQ(*in.get<TopicA>(), 42);
  }

  // ResponsePort 缺少 RequestPort：启动期硬错误 TACT-E1002。
  {
    FakeApp app;
    RespA resp(app);
    EXPECT_THROW(
      {
        try {
          app.init();
        } catch (const std::logic_error & e) {
          EXPECT_NE(std::string(e.what()).find("TACT-E1002"), std::string::npos);
          throw;
        }
      },
      std::logic_error);
  }

  // InPort 缺少 OutPort：启动期硬错误 TACT-E1001。
  {
    FakeApp app;
    InA in(app);
    EXPECT_THROW(
      {
        try {
          app.init();
        } catch (const std::logic_error & e) {
          EXPECT_NE(std::string(e.what()).find("TACT-E1001"), std::string::npos);
          throw;
        }
      },
      std::logic_error);
  }
}

TEST(Port, SelfTriggerSenderStopUnblocksDeliver)
{
  FakeApp app;
  RespA out(app);
  ReqA in(app);
  app.init();

  std::thread sender([&] { out.deliver<TopicA>(1); });
  // 等待交付进入槽位，确保随后测试的是正在阻塞的发送端。
  in.wait_until(0);
  out.request_stop();
  sender.join();
}

TEST(Port, MixStreamOutWithRequestThrows)
{
  FakeApp app;
  OutA out(app);
  EXPECT_THROW(
    (tact::Module<FakeApp, tact::SelfTrigger, tact::TypedRequestPort<int, TopicA>>(app)),
    std::logic_error);
}

}  // namespace
