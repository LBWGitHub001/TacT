#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

#if defined(__linux__)
#include <pthread.h>
#endif

#include "tact/tact.hpp"

#ifdef TACT_WITH_YAML
#include "tact/component/parameter.hpp"
#endif

namespace
{

// --- Timestamp ---
TEST(P1FeaturesTest, TimestampNowAndArithmetic)
{
  const tact::Timestamp t0 = tact::Timestamp::from_ms(100);
  const tact::Timestamp t1 = tact::Timestamp::from_ms(125);
  EXPECT_EQ(t0.ns(), 100000000LL);
  EXPECT_DOUBLE_EQ(t0.us(), 100000.0);
  EXPECT_DOUBLE_EQ(t0.ms(), 100.0);
  EXPECT_DOUBLE_EQ(t0.s(), 0.1);
  EXPECT_EQ((t1 - t0), std::chrono::milliseconds(25));
  EXPECT_EQ((t0 + std::chrono::milliseconds(25)), t1);
  EXPECT_EQ((t1 - std::chrono::milliseconds(25)), t0);
  EXPECT_DOUBLE_EQ(t0.age_ms(t1), 25.0);
  EXPECT_EQ(tact::Timestamp::from_us(42).ns(), 42000LL);
  EXPECT_EQ(tact::Timestamp::from_s(0.5).ns(), 500000000LL);

  const tact::Timestamp a = tact::Timestamp::now();
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
  const tact::Timestamp b = tact::Timestamp::now();
  EXPECT_GT(b, a);
  EXPECT_GE(a.age_ms(b), 1.0);
  EXPECT_GE(a.age_ms(), 1.0);
}

// --- FixedRateTimer ---
struct FixedRateMod : tact::Module<tact::Application<>, tact::FixedRateTimer<12>>
{
  using Module::Module;
  int ticks = 0;
  std::string seen_thread_name;
  void run() override
  {
#if defined(__linux__)
    if (ticks == 0) {
      char buf[16]{};
      if (pthread_getname_np(pthread_self(), buf, sizeof(buf)) == 0) {
        seen_thread_name = buf;
      }
    }
#endif
    std::this_thread::sleep_for(std::chrono::milliseconds(4));
    if (++ticks >= 5) {
      this->parent().request_stop();
    }
  }
};

TEST(P1FeaturesTest, FixedRateTimerAndThreadSpec)
{
  tact::Application<> app;
  FixedRateMod mod(app);
  mod.thread_spec.name = "tact_worker_01";
  // 即使请求无权限的 RT 策略，也应优雅降级而不是崩溃。
  mod.thread_spec.policy = tact::ThreadPolicy::Fifo;
  mod.thread_spec.priority = 50;
  app.init();

  const auto start = std::chrono::steady_clock::now();
  app.spin();
  const auto elapsed_ms =
    std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - start)
      .count();

  EXPECT_EQ(mod.ticks, 5);
#if defined(__linux__)
  EXPECT_EQ(mod.seen_thread_name, "tact_worker_01");
#endif
#if !defined(__SANITIZE_THREAD__) && !defined(__SANITIZE_ADDRESS__)
  // FixedRateTimer(12ms) * 5 拍（每拍 run 4ms）约 60ms；fixed-delay 会是 ~80ms。
  EXPECT_GE(elapsed_ms, 50);
  EXPECT_LT(elapsed_ms, 120);
#else
  EXPECT_GE(elapsed_ms, 40);
#endif
}

TEST(P1FeaturesTest, FixedRateTimerStopsImmediately)
{
  tact::FixedRateTimer<5000> timer;
  std::thread t([&] {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    timer.request_stop();
  });
  const auto start = std::chrono::steady_clock::now();
  timer.wait();
  const auto elapsed_ms =
    std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - start)
      .count();
  t.join();
  EXPECT_LT(elapsed_ms, 500);
}

// --- ListenAny & ListenAll ---
struct MultiSrc : tact::Device<tact::Application<>,
                               tact::OutPort<int, "SrcA">,
                               tact::OutPort<int, "SrcB">>
{
  using Device::Device;
  void send_a(int v) { send<"SrcA">(int{v}); }
  void send_b(int v) { send<"SrcB">(int{v}); }
};

struct AnyConsumer : tact::Module<tact::Application<>,
                                  tact::ListenAny<"SrcA", "SrcB">,
                                  tact::InPort<int, "SrcA">,
                                  tact::InPort<int, "SrcB">>
{
  using Module::Module;
  std::atomic<int> wake_count{0};
  std::atomic<int> last_sum{0};
  void run() override
  {
    const int * a = peek<"SrcA">();
    const int * b = peek<"SrcB">();
    last_sum.store((a ? *a : 0) + (b ? *b : 0));
    wake_count.fetch_add(1);
  }
};

TEST(P1FeaturesTest, ListenAnyWakesOnEitherPort)
{
  tact::Application<MultiSrc, AnyConsumer> app;
  auto & src = app.getComponent<MultiSrc>();
  auto & consumer = app.getComponent<AnyConsumer>();
  src.external_event_source = true;
  app.init();

  std::thread spin_thread([&] { app.spin(); });

  src.send_a(10);
  for (int i = 0; i < 200 && consumer.wake_count.load() < 1; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_EQ(consumer.wake_count.load(), 1);
  EXPECT_EQ(consumer.last_sum.load(), 10);

  src.send_b(25);
  for (int i = 0; i < 200 && consumer.wake_count.load() < 2; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_EQ(consumer.wake_count.load(), 2);
  EXPECT_EQ(consumer.last_sum.load(), 35);

  app.request_stop();
  spin_thread.join();
}

struct AllSrc : tact::Device<tact::Application<>,
                             tact::OutPort<int, "AllA">,
                             tact::OutPort<int, "AllB">>
{
  using Device::Device;
  void send_a(int v) { send<"AllA">(int{v}); }
  void send_b(int v) { send<"AllB">(int{v}); }
};

struct AllConsumer : tact::Module<tact::Application<>,
                                  tact::ListenAll<"AllA", "AllB">,
                                  tact::InPort<int, "AllA">,
                                  tact::InPort<int, "AllB">>
{
  using Module::Module;
  std::atomic<int> wake_count{0};
  std::atomic<int> last_sum{0};
  void run() override
  {
    const int * a = peek<"AllA">();
    const int * b = peek<"AllB">();
    last_sum.store((a ? *a : 0) + (b ? *b : 0));
    wake_count.fetch_add(1);
  }
};

TEST(P1FeaturesTest, ListenAllWaitsForBothPortsEachRound)
{
  tact::Application<AllSrc, AllConsumer> app;
  auto & src = app.getComponent<AllSrc>();
  auto & consumer = app.getComponent<AllConsumer>();
  src.external_event_source = true;
  app.init();

  std::thread spin_thread([&] { app.spin(); });

  src.send_a(1);
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  EXPECT_EQ(consumer.wake_count.load(), 0);

  src.send_b(2);
  for (int i = 0; i < 200 && consumer.wake_count.load() < 1; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_EQ(consumer.wake_count.load(), 1);
  EXPECT_EQ(consumer.last_sum.load(), 3);

  src.send_a(10);
  std::this_thread::sleep_for(std::chrono::milliseconds(20));
  EXPECT_EQ(consumer.wake_count.load(), 1);

  src.send_b(20);
  for (int i = 0; i < 200 && consumer.wake_count.load() < 2; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_EQ(consumer.wake_count.load(), 2);
  EXPECT_EQ(consumer.last_sum.load(), 30);

  app.request_stop();
  spin_thread.join();
}

// --- ParamSchema full types + runtime guard ---
#ifdef TACT_WITH_YAML
TEST(P1FeaturesTest, ParamSchemaFullTypesAndRuntimeGuard)
{
  const std::string yaml =
    "enabled: true\n"
    "mode: auto\n"
    "retries: 3\n"
    "kp: 1.5\n"
    "gains: [1.0, 2.0, 3.0]\n";

  tact::ParamSchema schema;
  schema.require_bool("enabled")
    .require_string("mode")
    .require_int("retries", 0, 5)
    .require_double("kp", 0.0, 10.0)
    .require_vector("gains", 3);

  tact::Application<> app;
  tact::Parameter<tact::Application<>> param(app, yaml, schema);
  param.init();

  tact::ParamReader reader;
  reader.table = app.memory<tact::ParamTable, tact::ParamTopic>();
  auto kp = reader.ref<double>("kp");

  // 合法更新成功
  param.set("kp", 4.5);
  EXPECT_DOUBLE_EQ(*kp, 4.5);
  param.set("retries", 5);
  param.set("gains", std::vector<double>{4.0, 5.0, 6.0});

  // 越界更新抛出 TACT-E5006，且不污染原值与 ParamRef
  EXPECT_THROW(param.set("kp", 15.0), std::runtime_error);
  EXPECT_DOUBLE_EQ(*kp, 4.5);
  EXPECT_THROW(param.set("retries", 99), std::runtime_error);
  EXPECT_THROW(param.set("gains", std::vector<double>{1.0, 2.0}), std::runtime_error);
  // 类型错误抛 TACT-E5003
  EXPECT_THROW(param.set("mode", 123), std::runtime_error);
}
#endif

// --- bind_topology() / init_topology() ---
struct HardwareLikeDev : tact::Device<tact::Application<>>
{
  using Device::Device;
  tact::GlobalWrite<int, "TopoVal"> out;
  int topo_calls = 0;
  int init_calls = 0;

  void bind_topology() override
  {
    ++topo_calls;
    InitBus(out);
  }

  void init() override
  {
    ++init_calls;
  }
};

TEST(P1FeaturesTest, InitTopologySkipsHardwareInitAndRunsOnce)
{
  tact::Application<> app;
  HardwareLikeDev dev(app);

  app.init_topology();
  EXPECT_EQ(dev.topo_calls, 1);
  EXPECT_EQ(dev.init_calls, 0);
  EXPECT_TRUE(dev.out.bound());
  EXPECT_NE(app.struct_for_view().find("TopoVal"), std::string::npos);

  app.init();
  EXPECT_EQ(dev.topo_calls, 1);
  EXPECT_EQ(dev.init_calls, 1);
}

}  // namespace
