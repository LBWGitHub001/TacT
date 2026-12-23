#include <gtest/gtest.h>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "tact/tact.hpp"

#ifdef TACT_WITH_YAML
#include "tact/component/parameter.hpp"
#endif

#ifdef TACT_WITH_TF
#include "tact/tf/tf.hpp"
#endif

namespace
{

// --- 1. InPort peek() / consume() 测试 ---
TEST(V21ImprovementsTest, InPortPeekAndConsumeSemantics)
{
  tact::Application<> app;
  tact::OutPort<int, "StreamVal"> out;
  tact::InPort<int, "StreamVal"> in;
  out.bind(app);
  in.bind(app);

  EXPECT_EQ(in.peek(), nullptr);
  EXPECT_EQ(in.consume(), nullptr);

  out.send(42);

  // peek() 与 get() 粘性读取，不推进 consume 游标
  ASSERT_NE(in.peek(), nullptr);
  EXPECT_EQ(*in.peek(), 42);
  ASSERT_NE(in.get(), nullptr);
  EXPECT_EQ(*in.get(), 42);

  // consume() 消费当前 generation 一次
  const int * c1 = in.consume();
  ASSERT_NE(c1, nullptr);
  EXPECT_EQ(*c1, 42);

  // 同一 generation 再次 consume() 返回 nullptr，但 peek() 仍保持最新值
  EXPECT_EQ(in.consume(), nullptr);
  EXPECT_FALSE(static_cast<bool>(in.consume_handle()));
  ASSERT_NE(in.peek(), nullptr);
  EXPECT_EQ(*in.peek(), 42);

  // 上游发布新 generation 后，consume_handle() 再次返回有效句柄
  out.send(99);
  auto h = in.consume_handle();
  ASSERT_TRUE(static_cast<bool>(h));
  EXPECT_EQ(*h, 99);
  EXPECT_EQ(in.consume(), nullptr);
}

TEST(V21ImprovementsTest, InPortConcurrentConsumeSingleDeliveryPerGeneration)
{
  tact::Application<> app;
  tact::OutPort<int, "ConcurrentVal"> out;
  tact::InPort<int, "ConcurrentVal"> in;
  out.bind(app);
  in.bind(app);

  std::atomic<int> consumed_count{0};
  for (int gen = 1; gen <= 100; ++gen) {
    out.send(int(gen));
    std::thread t1([&] {
      if (in.consume_handle()) {
        consumed_count.fetch_add(1, std::memory_order_relaxed);
      }
    });
    std::thread t2([&] {
      if (in.consume_handle()) {
        consumed_count.fetch_add(1, std::memory_order_relaxed);
      }
    });
    t1.join();
    t2.join();
  }
  EXPECT_EQ(consumed_count.load(), 100);
}

// --- 2. GSM latest_handle() 与全句柄 bound() 测试 ---
TEST(V21ImprovementsTest, GlobalBusLatestHandleAndBound)
{
  tact::GlobalMemoryBank gbank;
  auto & bus = gbank.memory<int, tact::Topic<"GVal">>();

  tact::GlobalBus<int, tact::Topic<"GVal">>::ReadOnly ro;
  tact::GlobalBus<int, tact::Topic<"GVal">>::WriteOnly wo;
  tact::GlobalBus<int, tact::Topic<"GVal">>::ReadWrite rw;
  EXPECT_FALSE(ro.bound());
  EXPECT_FALSE(wo.bound());
  EXPECT_FALSE(rw.bound());

  ro = bus;
  wo = bus;
  rw = bus;
  EXPECT_TRUE(ro.bound());
  EXPECT_TRUE(wo.bound());
  EXPECT_TRUE(rw.bound());

  EXPECT_FALSE(ro.latest_handle().has_value());
  wo.put(tact::Timestamp(10), 123);
  auto h1 = ro.latest_handle();
  ASSERT_TRUE(h1.has_value());
  EXPECT_EQ(**h1, 123);

  // 跨线程/后续写入覆盖后，已持有的 DataHandle 依然安全有效
  for (int i = 0; i < 32; ++i) {
    wo.put(tact::Timestamp(20 + i), 200 + i);
  }
  EXPECT_EQ(**h1, 123);
  auto h2 = rw.latest_handle();
  ASSERT_TRUE(h2.has_value());
  EXPECT_EQ(**h2, 231);

  tact::LocalMemoryBank lbank;
  auto & lbus = lbank.local<int, tact::Topic<"LVal">>();
  tact::LocalBus<int, tact::Topic<"LVal">>::ReadOnly lro;
  tact::LocalBus<int, tact::Topic<"LVal">>::WriteOnly lwo;
  tact::LocalBus<int, tact::Topic<"LVal">>::ReadWrite lrw;
  EXPECT_FALSE(lro.bound());
  EXPECT_FALSE(lwo.bound());
  EXPECT_FALSE(lrw.bound());
  lro = lbus;
  lwo = lbus;
  lrw = lbus;
  EXPECT_TRUE(lro.bound());
  EXPECT_TRUE(lwo.bound());
  EXPECT_TRUE(lrw.bound());
}

#ifdef TACT_WITH_TF
struct FrameA {};
struct FrameB {};
using EdgeAB = tact::tf::DynamicEdge<FrameA, FrameB, 16>;

struct TfWriterDevice : tact::Device<tact::Application<>>
{
  using Base = tact::Device<tact::Application<>>;
  using Base::Base;

  tact::tf::TransformBus<EdgeAB>::WriteOnly tf_w;

  void init() override { InitBus(tf_w); }
};

struct TfReaderModule : tact::Module<tact::Application<>, tact::Timer<10>>
{
  using Base = tact::Module<tact::Application<>, tact::Timer<10>>;
  using Base::Base;

  tact::tf::TransformBus<EdgeAB>::ReadOnly tf_r;

  void init() override { InitBus(tf_r); }
  void run() override {}
};

TEST(V21ImprovementsTest, InitBusSupportsTransformBusInDeviceAndModule)
{
  tact::Application<> app;
  TfWriterDevice dev(app);
  TfReaderModule mod(app);
  dev.init();
  mod.init();

  ASSERT_TRUE(dev.tf_w.bound());
  ASSERT_TRUE(mod.tf_r.bound());

  EXPECT_TRUE(dev.tf_w.put(
    tact::Timestamp(100),
    tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(1.0, 2.0, 3.0))));
  auto res = mod.tf_r.lookup(tact::Timestamp(100));
  ASSERT_TRUE(static_cast<bool>(res));
  EXPECT_NEAR(res.value.translation.x(), 1.0, 1e-12);
}

struct TfInitWriterDevice : tact::Device<tact::Application<>>
{
  using Base = tact::Device<tact::Application<>>;
  using Base::Base;

  tact::tf::TransformBus<EdgeAB>::WriteOnly tf_w;

  void init() override { initTransform(tf_w); }
};

struct TfInitViewModule : tact::Module<tact::Application<>, tact::Timer<10>>
{
  using Base = tact::Module<tact::Application<>, tact::Timer<10>>;
  using Base::Base;

  tact::tf::TfView<tact::tf::TfGraph<EdgeAB>> tf_view;

  void init() override { initTransform(tf_view); }
  void run() override {}
};

TEST(V21ImprovementsTest, InitTransformExportsTopLevelTransformsJson)
{
  tact::Application<> app;
  TfInitWriterDevice dev(app);
  TfInitViewModule mod(app);
  dev.init();
  mod.init();

  const std::string json = app.struct_for_view();
  EXPECT_NE(json.find("\"transforms\": ["), std::string::npos);
  EXPECT_NE(json.find("\"static\": false"), std::string::npos);
  EXPECT_NE(json.find("\"capacity\": 16"), std::string::npos);
  EXPECT_NE(json.find("\"writes\": true"), std::string::npos);
  EXPECT_NE(json.find("\"reads\": true"), std::string::npos);
}
#endif

#ifdef TACT_WITH_YAML
TEST(V21ImprovementsTest, ParamRefLiveHotTuningAndParamWatcherPrefix)
{
  tact::Application<> app;
  const std::string yaml_text =
    "gimbal:\n"
    "  kp: 1.5\n"
    "  kd: 0.2\n"
    "ekf:\n"
    "  q: 0.01\n"
    "ekf2:\n"
    "  q: 0.5\n"
    "mode: auto\n";

  tact::Parameter<tact::Application<>> param_mod(app, yaml_text);
  param_mod.init();

  tact::ParamReader reader;
  reader.table = app.memory<tact::ParamTable, tact::ParamTopic>();

  // 1) ParamRef<T> 零样板热调参
  auto kp = reader.ref<double>("gimbal.kp");
  auto mode = reader.ref<std::string>("mode");
  ASSERT_TRUE(kp.bound());
  EXPECT_DOUBLE_EQ(*kp, 1.5);
  EXPECT_EQ(*mode, "auto");

  // 2) ParamWatcher 按点号前缀监听
  auto ekf_watcher = reader.watch("ekf.");
  ASSERT_TRUE(ekf_watcher.bound());
  // 首次调用返回 true
  EXPECT_TRUE(ekf_watcher.changed());
  EXPECT_FALSE(ekf_watcher.changed());

  // 不存在的前缀 fail-fast 抛异常
  EXPECT_THROW((void)reader.watch("nonexistent.prefix"), std::runtime_error);

  // OmniScope 修改 gimbal.kp：ParamRef 立即生效，ekf_watcher 不误触发
  param_mod.set("gimbal.kp", 2.75);
  EXPECT_DOUBLE_EQ(*kp, 2.75);
  EXPECT_FALSE(ekf_watcher.changed());

  // 修改 ekf2.q：不能误匹配 "ekf" 前缀
  param_mod.set("ekf2.q", 0.9);
  EXPECT_FALSE(ekf_watcher.changed());

  // 修改 ekf.q：ekf_watcher 触发一次
  param_mod.set("ekf.q", 0.05);
  EXPECT_TRUE(ekf_watcher.changed());
  EXPECT_FALSE(ekf_watcher.changed());

  // 字符串 ParamRef 热更新
  param_mod.set("mode", std::string("manual"));
  EXPECT_EQ(*mode, "manual");
}
#endif

// --- 4. check_application 兼容 Initial ---
struct DummyInitial : tact::Initial<tact::Application<>>
{
  using Base = tact::Initial<tact::Application<>>;
  using Base::Base;
  void init() override {}
};

struct DummyTimerMod : tact::Module<tact::Application<>, tact::Timer<10>>
{
  using Base = tact::Module<tact::Application<>, tact::Timer<10>>;
  using Base::Base;
  void run() override {}
};

TEST(V21ImprovementsTest, CheckApplicationAcceptsInitialAndTimerModule)
{
  static_assert(tact::check_application<DummyInitial, DummyTimerMod>());
  SUCCEED();
}

}  // namespace
