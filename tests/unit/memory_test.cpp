#include <atomic>
#include <stdexcept>
#include <thread>

#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/memory/global_memory.hpp"
#include "framework/memory/local_memory.hpp"
#include "framework/memory/memory_bank.hpp"
#include "framework/memory/pick_memory.hpp"
#include "framework/module/module.hpp"
#include "framework/plugin/plugin.hpp"
#include "gtest/gtest.h"

namespace
{

struct GimbalFrame {};
struct ChassisState {};
struct DetectFsm {};

TEST(Memory, GlobalAtHitAndMiss)
{
  refactor::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(refactor::Timestamp{10}, refactor::DataHandle<int>(3));
  auto hit = gimbal.at(refactor::Timestamp{10});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(*hit->get(), 3);
  EXPECT_FALSE(gimbal.at(refactor::Timestamp{11}).has_value());
}

TEST(Memory, GlobalRejectsDecreasingTimestamp)
{
  refactor::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(refactor::Timestamp{10}, refactor::DataHandle<int>(1));
  gimbal.put(refactor::Timestamp{9}, refactor::DataHandle<int>(2));
  auto hit = gimbal.at(refactor::Timestamp{10});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(*hit->get(), 1);
  EXPECT_FALSE(gimbal.at(refactor::Timestamp{9}).has_value());
}

TEST(Memory, GlobalSameTimestampOverwrites)
{
  refactor::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(refactor::Timestamp{10}, refactor::DataHandle<int>(1));
  gimbal.put(refactor::Timestamp{10}, refactor::DataHandle<int>(2));
  EXPECT_EQ(*gimbal.at(refactor::Timestamp{10})->get(), 2);
}

TEST(Memory, LocalPutGet)
{
  refactor::LocalMemory<int, DetectFsm> fsm;
  EXPECT_EQ(fsm.get(), nullptr);
  fsm.put(refactor::DataHandle<int>(5));
  ASSERT_NE(fsm.get(), nullptr);
  EXPECT_EQ(*fsm.get(), 5);
}

TEST(Memory, PickMemoryByTopic)
{
  refactor::GlobalMemory<int, GimbalFrame> gimbal{2};
  refactor::GlobalMemory<double, ChassisState> chassis{2};
  gimbal.put(refactor::Timestamp{1}, refactor::DataHandle<int>(42));
  auto & picked = refactor::pick_memory<GimbalFrame>(gimbal, chassis);
  EXPECT_EQ(*picked.at(refactor::Timestamp{1})->get(), 42);
  auto & picked_ch = refactor::pick_memory<ChassisState>(gimbal, chassis);
  picked_ch.put(refactor::Timestamp{1}, refactor::DataHandle<double>(1.5));
  EXPECT_DOUBLE_EQ(*picked_ch.at(refactor::Timestamp{1})->get(), 1.5);
}

TEST(Memory, ModuleSeesGlobalBusReference)
{
  refactor::GlobalMemory<int, GimbalFrame> gimbal{2};
  refactor::GlobalBus<int, GimbalFrame> & bus = gimbal;
  bus.put(refactor::Timestamp{1}, refactor::DataHandle<int>(8));
  EXPECT_EQ(*bus.at(refactor::Timestamp{1})->get(), 8);
}

struct FakeApp : refactor::Application<>
{};

struct FakeMod : refactor::Module<FakeApp, refactor::SelfTrigger>
{
  using Module::Module;
};

struct FakeStage : refactor::Stage<FakeMod>
{
  using Stage::Stage;
};

TEST(Memory, CreateGlobalBusLazyAndSameObject)
{
  FakeApp app;
  auto & a = app.CreateGlobalBus<int, GimbalFrame>();
  a.put(refactor::Timestamp{1}, refactor::DataHandle<int>(7));
  FakeMod mod(app);
  auto & b = mod.CreateGlobalBus<int, GimbalFrame>();
  FakeStage stage(mod);
  auto & c = stage.CreateGlobalBus<int, GimbalFrame>();
  EXPECT_EQ(&a, &b);
  EXPECT_EQ(&b, &c);
  EXPECT_EQ(*c.at(refactor::Timestamp{1})->get(), 7);
}

TEST(Memory, TwoApplicationsDoNotShareGlobal)
{
  FakeApp app1;
  FakeApp app2;
  app1.CreateGlobalBus<int, GimbalFrame>().put(
    refactor::Timestamp{1}, refactor::DataHandle<int>(1));
  app2.CreateGlobalBus<int, GimbalFrame>().put(
    refactor::Timestamp{1}, refactor::DataHandle<int>(2));
  EXPECT_EQ((*app1.CreateGlobalBus<int, GimbalFrame>().at(refactor::Timestamp{1})->get()), 1);
  EXPECT_EQ((*app2.CreateGlobalBus<int, GimbalFrame>().at(refactor::Timestamp{1})->get()), 2);
}

TEST(Memory, CreateLocalBusLazyAndSameObject)
{
  FakeApp app;
  FakeMod mod(app);
  auto & a = mod.CreateLocalBus<int, DetectFsm>();
  a.put(refactor::DataHandle<int>(3));
  FakeStage stage(mod);
  auto & b = stage.CreateLocalBus<int, DetectFsm>();
  EXPECT_EQ(&a, &b);
  EXPECT_EQ(*b.get(), 3);
}

TEST(Memory, TwoModulesDoNotShareLocal)
{
  FakeApp app;
  FakeMod m1(app);
  FakeMod m2(app);
  m1.CreateLocalBus<int, DetectFsm>().put(refactor::DataHandle<int>(1));
  m2.CreateLocalBus<int, DetectFsm>().put(refactor::DataHandle<int>(2));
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
  refactor::GlobalMemory<int, GimbalFrame> gimbal{2};
  gimbal.put(refactor::Timestamp{1}, refactor::DataHandle<int>(10));
  gimbal.put(refactor::Timestamp{2}, refactor::DataHandle<int>(20));
  gimbal.put(refactor::Timestamp{3}, refactor::DataHandle<int>(30));
  EXPECT_FALSE(gimbal.at(refactor::Timestamp{1}).has_value());
  ASSERT_TRUE(gimbal.at(refactor::Timestamp{2}).has_value());
  EXPECT_EQ(*gimbal.at(refactor::Timestamp{2})->get(), 20);
  ASSERT_TRUE(gimbal.at(refactor::Timestamp{3}).has_value());
  EXPECT_EQ(*gimbal.at(refactor::Timestamp{3})->get(), 30);
}

TEST(Memory, GlobalEmptyHandlePutIgnored)
{
  refactor::GlobalMemory<int, GimbalFrame> gimbal{2};
  gimbal.put(refactor::Timestamp{1}, refactor::DataHandle<int>{});
  EXPECT_FALSE(gimbal.at(refactor::Timestamp{1}).has_value());
}

TEST(Memory, LocalEmptyHandlePutClears)
{
  refactor::LocalMemory<int, DetectFsm> fsm;
  fsm.put(refactor::DataHandle<int>(5));
  ASSERT_NE(fsm.get(), nullptr);
  fsm.put(refactor::DataHandle<int>{});
  EXPECT_EQ(fsm.get(), nullptr);
}

TEST(Memory, GlobalConcurrentPutAt)
{
  constexpr int kPuts = 20000;
  refactor::GlobalMemory<int, GimbalFrame> gimbal{16};
  std::atomic<bool> writer_done{false};
  std::atomic<int> bad_reads{0};

  std::thread writer([&] {
    for (int i = 1; i <= kPuts; ++i) {
      gimbal.put(refactor::Timestamp{i}, refactor::DataHandle<int>(i * 2));
    }
    writer_done.store(true);
  });

  auto reader = [&] {
    while (!writer_done.load()) {
      for (int t = 1; t <= 64; ++t) {
        auto hit = gimbal.at(refactor::Timestamp{t});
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
  ASSERT_TRUE(gimbal.at(refactor::Timestamp{kPuts}).has_value());
  EXPECT_EQ(*gimbal.at(refactor::Timestamp{kPuts})->get(), kPuts * 2);
}

TEST(Memory, GlobalLatestKeyOverwritesConcurrently)
{
  refactor::GlobalMemory<int, GimbalFrame> latest{16};
  const refactor::Timestamp key{0};
  std::atomic<bool> stop{false};
  std::atomic<int> bad_reads{0};

  std::thread writer([&] {
    for (int i = 1; i <= 20000; ++i) {
      latest.put(key, refactor::DataHandle<int>(i));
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

}  // namespace
