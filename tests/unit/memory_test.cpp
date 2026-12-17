#include <atomic>
#include <stdexcept>
#include <thread>

#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/memory/global_memory.hpp"
#include "tact/memory/local_memory.hpp"
#include "tact/core/memory/memory_bank.hpp"
#include "tact/core/memory/pick_memory.hpp"
#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "gtest/gtest.h"

namespace
{

struct GimbalFrame {};
struct ChassisState {};
struct DetectFsm {};

TEST(Memory, GlobalAtHitAndMiss)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(tact::Timestamp{10}, 3);
  auto hit = gimbal.at(tact::Timestamp{10});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(*hit->get(), 3);
  EXPECT_FALSE(gimbal.at(tact::Timestamp{11}).has_value());
}

TEST(Memory, GlobalRejectsDecreasingTimestamp)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(tact::Timestamp{10}, tact::DataHandle<int>(1));
  gimbal.put(tact::Timestamp{9}, tact::DataHandle<int>(2));
  auto hit = gimbal.at(tact::Timestamp{10});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(*hit->get(), 1);
  EXPECT_FALSE(gimbal.at(tact::Timestamp{9}).has_value());
}

TEST(Memory, GlobalSameTimestampOverwrites)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(tact::Timestamp{10}, tact::DataHandle<int>(1));
  gimbal.put(tact::Timestamp{10}, tact::DataHandle<int>(2));
  EXPECT_EQ(*gimbal.at(tact::Timestamp{10})->get(), 2);
}

TEST(Memory, LocalPutGet)
{
  tact::LocalMemory<int, DetectFsm> fsm;
  EXPECT_EQ(fsm.get(), nullptr);
  EXPECT_THROW(fsm.value(), std::logic_error);
  EXPECT_EQ(fsm.get_or(-1), -1);
  fsm.put(5);
  ASSERT_NE(fsm.get(), nullptr);
  EXPECT_EQ(*fsm.get(), 5);
  EXPECT_EQ(fsm.value(), 5);
  EXPECT_EQ(fsm.get_or(-1), 5);
}

TEST(Memory, PickMemoryByTopic)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{2};
  tact::GlobalMemory<double, ChassisState> chassis{2};
  gimbal.put(tact::Timestamp{1}, tact::DataHandle<int>(42));
  auto & picked = tact::pick_memory<GimbalFrame>(gimbal, chassis);
  EXPECT_EQ(*picked.at(tact::Timestamp{1})->get(), 42);
  auto & picked_ch = tact::pick_memory<ChassisState>(gimbal, chassis);
  picked_ch.put(tact::Timestamp{1}, tact::DataHandle<double>(1.5));
  EXPECT_DOUBLE_EQ(*picked_ch.at(tact::Timestamp{1})->get(), 1.5);
}

TEST(Memory, ModuleSeesGlobalBusReference)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{2};
  tact::GlobalBus<int, GimbalFrame> & bus = gimbal;
  bus.put(tact::Timestamp{1}, tact::DataHandle<int>(8));
  EXPECT_EQ(*bus.at(tact::Timestamp{1})->get(), 8);
}

struct FakeApp : tact::Application<>
{};

struct FakeMod : tact::Module<FakeApp, tact::SelfTrigger>
{
  using Module::Module;
};

struct FakeProcess : tact::Process<FakeMod>
{
  using Process::Process;
};

TEST(Memory, CreateGlobalBusLazyAndSameObject)
{
  FakeApp app;
  auto & a = app.CreateGlobalBus<int, GimbalFrame>();
  a.put(tact::Timestamp{1}, tact::DataHandle<int>(7));
  FakeMod mod(app);
  auto & b = mod.CreateGlobalBus<int, GimbalFrame>();
  FakeProcess stage(mod);
  auto & c = stage.CreateGlobalBus<int, GimbalFrame>();
  EXPECT_EQ(&a, &b);
  EXPECT_EQ(&b, &c);
  EXPECT_EQ(*c.at(tact::Timestamp{1})->get(), 7);
}

TEST(Memory, TwoApplicationsDoNotShareGlobal)
{
  FakeApp app1;
  FakeApp app2;
  app1.CreateGlobalBus<int, GimbalFrame>().put(
    tact::Timestamp{1}, tact::DataHandle<int>(1));
  app2.CreateGlobalBus<int, GimbalFrame>().put(
    tact::Timestamp{1}, tact::DataHandle<int>(2));
  EXPECT_EQ((*app1.CreateGlobalBus<int, GimbalFrame>().at(tact::Timestamp{1})->get()), 1);
  EXPECT_EQ((*app2.CreateGlobalBus<int, GimbalFrame>().at(tact::Timestamp{1})->get()), 2);
}

TEST(Memory, CreateLocalBusLazyAndSameObject)
{
  FakeApp app;
  FakeMod mod(app);
  auto & a = mod.CreateLocalBus<int, DetectFsm>();
  a.put(tact::DataHandle<int>(3));
  FakeProcess stage(mod);
  auto & b = stage.CreateLocalBus<int, DetectFsm>();
  EXPECT_EQ(&a, &b);
  EXPECT_EQ(*b.get(), 3);
}

TEST(Memory, TwoModulesDoNotShareLocal)
{
  FakeApp app;
  FakeMod m1(app);
  FakeMod m2(app);
  m1.CreateLocalBus<int, DetectFsm>().put(tact::DataHandle<int>(1));
  m2.CreateLocalBus<int, DetectFsm>().put(tact::DataHandle<int>(2));
  EXPECT_EQ((*m1.CreateLocalBus<int, DetectFsm>().get()), 1);
  EXPECT_EQ((*m2.CreateLocalBus<int, DetectFsm>().get()), 2);
}

TEST(Memory, SameTopicDifferentTypeThrows)
{
  FakeApp app;
  app.CreateGlobalBus<int, GimbalFrame>();
  EXPECT_THROW((app.CreateGlobalBus<double, GimbalFrame>()), std::logic_error);
  FakeMod mod(app);
  mod.CreateLocalBus<int, DetectFsm>();
  EXPECT_THROW((mod.CreateLocalBus<double, DetectFsm>()), std::logic_error);
}

TEST(Memory, GlobalCapacityDropsOldest)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{2};
  gimbal.put(tact::Timestamp{1}, tact::DataHandle<int>(10));
  gimbal.put(tact::Timestamp{2}, tact::DataHandle<int>(20));
  gimbal.put(tact::Timestamp{3}, tact::DataHandle<int>(30));
  EXPECT_FALSE(gimbal.at(tact::Timestamp{1}).has_value());
  ASSERT_TRUE(gimbal.at(tact::Timestamp{2}).has_value());
  EXPECT_EQ(*gimbal.at(tact::Timestamp{2})->get(), 20);
  ASSERT_TRUE(gimbal.at(tact::Timestamp{3}).has_value());
  EXPECT_EQ(*gimbal.at(tact::Timestamp{3})->get(), 30);
}

TEST(Memory, GlobalEmptyHandlePutIgnored)
{
  tact::GlobalMemory<int, GimbalFrame> gimbal{2};
  gimbal.put(tact::Timestamp{1}, tact::DataHandle<int>{});
  EXPECT_FALSE(gimbal.at(tact::Timestamp{1}).has_value());
}

TEST(Memory, LocalEmptyHandlePutClears)
{
  tact::LocalMemory<int, DetectFsm> fsm;
  fsm.put(tact::DataHandle<int>(5));
  ASSERT_NE(fsm.get(), nullptr);
  fsm.put(tact::DataHandle<int>{});
  EXPECT_EQ(fsm.get(), nullptr);
}

TEST(Memory, GlobalConcurrentPutAt)
{
  constexpr int kPuts = 20000;
  tact::GlobalMemory<int, GimbalFrame> gimbal{16};
  std::atomic<bool> writer_done{false};
  std::atomic<int> bad_reads{0};

  std::thread writer([&] {
    for (int i = 1; i <= kPuts; ++i) {
      gimbal.put(tact::Timestamp{i}, tact::DataHandle<int>(i * 2));
    }
    writer_done.store(true);
  });

  auto reader = [&] {
    while (!writer_done.load()) {
      for (int t = 1; t <= 64; ++t) {
        auto hit = gimbal.at(tact::Timestamp{t});
        if (hit.has_value() && *hit->get() != t * 2) {
          bad_reads.fetch_add(1);
        }
      }
    }
  };
  std::thread r1(reader);
  std::thread r2(reader);

  writer.join();
  r1.join();
  r2.join();

  EXPECT_EQ(bad_reads.load(), 0);
  ASSERT_TRUE(gimbal.at(tact::Timestamp{kPuts}).has_value());
  EXPECT_EQ(*gimbal.at(tact::Timestamp{kPuts})->get(), kPuts * 2);
}

TEST(Memory, GlobalLatestKeyOverwritesConcurrently)
{
  tact::GlobalMemory<int, GimbalFrame> latest{16};
  const tact::Timestamp key{0};
  std::atomic<bool> stop{false};
  std::atomic<int> bad_reads{0};

  std::thread writer([&] {
    for (int i = 1; i <= 20000; ++i) {
      latest.put(key, tact::DataHandle<int>(i));
    }
    stop.store(true);
  });
  std::thread reader([&] {
    int last = 0;
    while (!stop.load()) {
      auto hit = latest.at(key);
      if (!hit.has_value()) {
        continue;
      }
      const int v = *hit->get();
      if (v < last) {
        bad_reads.fetch_add(1);
      }
      last = v;
    }
  });
  writer.join();
  reader.join();

  EXPECT_EQ(bad_reads.load(), 0);
  EXPECT_EQ(*latest.at(key)->get(), 20000);
}

TEST(Memory, ZeroCapacityRetainsLatestAndPinnedHandles)
{
  tact::GlobalMemory<int, GimbalFrame> memory{0};
  const tact::Timestamp first{-1};
  memory.put(first, 1);
  const auto original = memory.at(first);
  ASSERT_TRUE(original);
  memory.put(first, 2);
  const auto replacement = memory.at(first);
  ASSERT_TRUE(replacement);

  // 覆盖和淘汰只移除表内的所有权，读者持有的两代数据都应继续有效。
  memory.put(tact::Timestamp{0}, 3);
  EXPECT_FALSE(memory.at(first));
  EXPECT_EQ(memory.value(), 3);
  EXPECT_EQ(**original, 1);
  EXPECT_EQ(**replacement, 2);
}

TEST(Memory, RejectedWritesDoNotAdvanceTimestampOrEvictSamples)
{
  tact::GlobalMemory<int, GimbalFrame> memory{2};
  memory.put(tact::Timestamp{1}, 1);
  memory.put(tact::Timestamp{2}, 2);
  memory.put(tact::Timestamp{4}, tact::DataHandle<int>{});
  memory.put(tact::Timestamp{1}, 99);
  const auto oldest = memory.at(tact::Timestamp{1});
  ASSERT_TRUE(oldest);
  EXPECT_EQ(**oldest, 1);
  EXPECT_EQ(memory.value(), 2);

  // 空句柄的时间戳 4 不能阻止随后写入时间戳 3。
  memory.put(tact::Timestamp{3}, 3);
  EXPECT_FALSE(memory.at(tact::Timestamp{1}));
  EXPECT_TRUE(memory.at(tact::Timestamp{2}));
  EXPECT_EQ(memory.value(), 3);
}

}  // namespace
