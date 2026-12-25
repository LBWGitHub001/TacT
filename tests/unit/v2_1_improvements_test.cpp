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

// --- 5. P0 回归测试 ---
struct UsingExportMod : tact::Module<tact::Application<>, tact::Timer<10>,
                                     tact::InPort<int, "UsingIn">,
                                     tact::OutPort<int, "UsingOut">>
{
  using Module::Module;
  int last_peek = 0;
  int last_consume = 0;
  void run() override
  {
    if (const int * p = peek<"UsingIn">()) last_peek = *p;
    if (auto h = peek_handle<"UsingIn">()) last_peek = *h;
    if (const int * c = consume<"UsingIn">()) last_consume = *c;
    if (auto ch = consume_handle<"UsingIn">()) last_consume = *ch;
    send<"UsingOut">(int{last_peek});
  }
};

struct UsingExportDev : tact::Device<tact::Application<>,
                                     tact::OutPort<int, "UsingIn">,
                                     tact::InPort<int, "UsingOut">>
{
  using Device::Device;
  void push(int v) { send<"UsingIn">(int{v}); }
  int pull_peek() const
  {
    const int * p = peek<"UsingOut">();
    return p ? *p : -1;
  }
  int pull_consume()
  {
    auto h = consume_handle<"UsingOut">();
    return h ? *h : -1;
  }
};

TEST(V21ImprovementsTest, ComponentUsingExportsWorkForPeekAndConsume)
{
  static_assert(requires(UsingExportMod & m) {
    m.peek<"UsingIn">();
    m.peek_handle<"UsingIn">();
    m.consume<"UsingIn">();
    m.consume_handle<"UsingIn">();
  });
  static_assert(requires(UsingExportDev & d) {
    d.peek<"UsingOut">();
    d.peek_handle<"UsingOut">();
    d.consume<"UsingOut">();
    d.consume_handle<"UsingOut">();
  });

  tact::Application<> app;
  UsingExportDev dev(app);
  UsingExportMod mod(app);
  app.init();

  dev.push(77);
  mod.spin_once();
  EXPECT_EQ(mod.last_peek, 77);
  EXPECT_EQ(dev.pull_peek(), 77);
  EXPECT_EQ(dev.pull_consume(), 77);
  EXPECT_EQ(dev.pull_consume(), -1);
}

TEST(V21ImprovementsTest, ResponsePortEmptyHandleDoesNotDeadlockAndRequestTakeSafe)
{
  tact::Application<> app;
  tact::ResponsePort<int, "RelVal"> resp;
  tact::RequestPort<int, "RelVal"> req;
  resp.bind(app);
  req.bind(app);

  // 发送空句柄应立即返回，不会死锁。
  resp.deliver(tact::DataHandle<int>{});

  std::atomic<int> received{0};
  std::thread consumer([&] {
    for (int i = 0; i < 50; ) {
      if (const int * v = req.take()) {
        if (*v > received.load()) {
          received.store(*v);
        }
        if (*v == 50) break;
      } else {
        std::this_thread::yield();
      }
      if (received.load() == i + 1) ++i;
    }
  });
  for (int i = 1; i <= 50; ++i) {
    resp.deliver(int{i});
  }
  consumer.join();
  EXPECT_EQ(received.load(), 50);
}

TEST(V21ImprovementsTest, ConsumeHandleNoRegressionUnderContention)
{
  tact::Application<> app;
  tact::OutPort<int, "StressVal"> out;
  tact::InPort<int, "StressVal"> in;
  out.bind(app);
  in.bind(app);

  std::atomic<bool> stop{false};
  std::atomic<int> dup_count{0};
  std::atomic<int> max_seen{0};
  std::mutex seen_mu;
  std::vector<int> seen(501, 0);

  auto worker = [&] {
    while (!stop.load(std::memory_order_acquire)) {
      if (auto h = in.consume_handle()) {
        const int v = *h;
        if (v >= 1 && v <= 500) {
          std::lock_guard<std::mutex> lock(seen_mu);
          if (++seen[v] > 1) {
            dup_count.fetch_add(1, std::memory_order_relaxed);
          }
          if (v > max_seen.load()) max_seen.store(v);
        }
      } else {
        std::this_thread::yield();
      }
    }
  };

  std::thread t1(worker);
  std::thread t2(worker);
  std::thread t3(worker);
  for (int i = 1; i <= 500; ++i) {
    out.send(int{i});
    if (i % 5 == 0) std::this_thread::yield();
  }
  stop.store(true, std::memory_order_release);
  t1.join();
  t2.join();
  t3.join();

  EXPECT_EQ(dup_count.load(), 0);
  EXPECT_GT(max_seen.load(), 0);
}

#ifdef TACT_WITH_TF
struct InitBusTfWriterDev : tact::Device<tact::Application<>>
{
  using Base = tact::Device<tact::Application<>>;
  using Base::Base;
  tact::tf::TransformBus<EdgeAB>::WriteOnly tf_w;
  void init() override { InitBus(tf_w); }
};

struct InitBusTfViewMod : tact::Module<tact::Application<>, tact::Timer<10>>
{
  using Base = tact::Module<tact::Application<>, tact::Timer<10>>;
  using Base::Base;
  tact::tf::TfView<tact::tf::TfGraph<EdgeAB>> view;
  void init() override { InitBus(view); }
  void run() override {}
};

TEST(V21ImprovementsTest, InitBusExportsTransformsAndTfSafetyChecks)
{
  tact::Application<> app;
  InitBusTfWriterDev dev(app);
  InitBusTfViewMod mod(app);
  dev.init();
  mod.init();

  const std::string json = app.struct_for_view();
  EXPECT_NE(json.find("\"transforms\": ["), std::string::npos);
  EXPECT_NE(json.find("\"writes\": true"), std::string::npos);
  EXPECT_NE(json.find("\"reads\": true"), std::string::npos);

  // StaticEdge 二次写入应抛异常，避免运行期数据竞争。
  using StaticAB = tact::tf::StaticEdge<FrameA, FrameB>;
  tact::GlobalMemoryBank bank;
  auto ws = tact::tf::transform_writer<StaticAB>(bank);
  ws.set(tact::tf::Transform::identity());
  EXPECT_THROW(ws.set(tact::tf::Transform::identity()), std::logic_error);

  // 未初始化 TfView 同帧查询也必须报 E4009。
  tact::tf::TfView<tact::tf::TfGraph<StaticAB>> unbound;
  try {
    (void)unbound.lookup<FrameA, FrameA>(tact::Timestamp{0});
    FAIL() << "expected E4009";
  } catch (const std::logic_error & e) {
    EXPECT_NE(std::string(e.what()).find("TACT-E4009"), std::string::npos);
  }

  // MemoryBank 同一 Topic 混用不同 Mem 实现类型应报 E4001。
  tact::GlobalMemoryBank conflict_bank;
  (void)conflict_bank.memory<tact::tf::Transform, StaticAB>();
  try {
    (void)tact::tf::transform_memory<StaticAB>(conflict_bank);
    FAIL() << "expected E4001";
  } catch (const std::logic_error & e) {
    EXPECT_NE(std::string(e.what()).find("TACT-E4001"), std::string::npos);
  }
}
#endif

#ifdef TACT_WITH_YAML
TEST(V21ImprovementsTest, ParamWatcherLockFreeConcurrentAndQuotedScalars)
{
  const std::string yaml_text =
    "ekf:\n"
    "  q: 1.0\n"
    "  r: 2.0\n"
    "flag_str: \"true\"\n"
    "num_str: \"1.0\"\n";
  tact::Application<> app;
  tact::Parameter<tact::Application<>> param(app, yaml_text);
  param.init();

  tact::ParamReader reader;
  reader.table = app.memory<tact::ParamTable, tact::ParamTopic>();
  EXPECT_EQ(reader.get<std::string>("flag_str"), "true");
  EXPECT_EQ(reader.get<std::string>("num_str"), "1.0");

  auto watcher = reader.watch("ekf");
  auto q_ref = reader.ref<double>("ekf.q");
  ASSERT_TRUE(watcher.changed());

  std::atomic<bool> stop{false};
  std::thread writer([&] {
    for (int i = 1; i <= 200; ++i) {
      param.set("ekf.q", static_cast<double>(i));
      param.set("ekf.r", static_cast<double>(i) * 2.0);
    }
    stop.store(true, std::memory_order_release);
  });

  int updates = 0;
  while (!stop.load(std::memory_order_acquire)) {
    if (watcher.changed()) {
      const double q = watcher.table().get_as<double>("ekf.q");
      const double r = watcher.table().get_as<double>("ekf.r");
      EXPECT_GE(q, 1.0);
      EXPECT_GE(r, 2.0);
      EXPECT_GE(*q_ref, 1.0);
      ++updates;
    }
  }
  writer.join();
  EXPECT_DOUBLE_EQ(*q_ref, 200.0);
  EXPECT_GE(updates, 0);
}
#endif

struct SiblingLocalA : tact::Module<tact::Application<>, tact::Timer<10>>
{
  using Module::Module;
  tact::LocalRW<int, "SharedName"> local_slot;
  void init() override { InitBus(local_slot); }
  void run() override {}
};

struct SiblingLocalB : tact::Module<tact::Application<>, tact::Timer<10>>
{
  using Module::Module;
  tact::LocalRW<int, "SharedName"> local_slot;
  void init() override { InitBus(local_slot); }
  void run() override {}
};

TEST(V21ImprovementsTest, SiblingLocalBusLinksKeepDistinctHosts)
{
  tact::Application<> app;
  SiblingLocalA a(app);
  SiblingLocalB b(app);
  app.init();
  const std::string json = app.struct_for_view();
  EXPECT_NE(json.find("\"host\": \"0.0\""), std::string::npos);
  EXPECT_NE(json.find("\"host\": \"0.1\""), std::string::npos);
}

struct DepInitial : tact::Initial<tact::Application<>>
{
  using Initial::Initial;
  int order = 0;
  void init() override { order = 1; }
};

struct DepDevice : tact::Device<tact::Application<>, tact::Depends<DepInitial>>
{
  using Device::Device;
  int seen = 0;
  void init() override { seen = getComponent<DepInitial>().order; }
};

struct DepRouter : tact::Router<tact::Application<>, tact::Depends<DepDevice>>
{
  using Router::Router;
  int seen = 0;
  void init() override { seen = getComponent<DepDevice>().seen; }
};

struct DepSecondInitial : tact::Initial<tact::Application<>, tact::Depends<DepRouter>>
{
  using Initial::Initial;
  int seen = 0;
  void init() override { seen = getComponent<DepRouter>().seen; }
};

TEST(V21ImprovementsTest, DeviceRouterAndInitialSupportDepends)
{
  tact::Application<DepSecondInitial, DepRouter, DepDevice, DepInitial> app;
  app.init();
  EXPECT_EQ(app.getComponent<DepDevice>().seen, 1);
  EXPECT_EQ(app.getComponent<DepRouter>().seen, 1);
  EXPECT_EQ(app.getComponent<DepSecondInitial>().seen, 1);
}

}  // namespace
