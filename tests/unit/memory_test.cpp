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
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(ckyf::Timestamp{10}, 3);
  auto hit = gimbal.at(ckyf::Timestamp{10});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(*hit->get(), 3);
  EXPECT_FALSE(gimbal.at(ckyf::Timestamp{11}).has_value());
}

TEST(Memory, GlobalRejectsDecreasingTimestamp)
{
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(ckyf::Timestamp{10}, ckyf::DataHandle<int>(1));
  gimbal.put(ckyf::Timestamp{9}, ckyf::DataHandle<int>(2));
  auto hit = gimbal.at(ckyf::Timestamp{10});
  ASSERT_TRUE(hit.has_value());
  EXPECT_EQ(*hit->get(), 1);
  EXPECT_FALSE(gimbal.at(ckyf::Timestamp{9}).has_value());
}

TEST(Memory, GlobalSameTimestampOverwrites)
{
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{4};
  gimbal.put(ckyf::Timestamp{10}, ckyf::DataHandle<int>(1));
  gimbal.put(ckyf::Timestamp{10}, ckyf::DataHandle<int>(2));
  EXPECT_EQ(*gimbal.at(ckyf::Timestamp{10})->get(), 2);
}

TEST(Memory, LocalPutGet)
{
  ckyf::LocalMemory<int, DetectFsm> fsm;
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
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{2};
  ckyf::GlobalMemory<double, ChassisState> chassis{2};
  gimbal.put(ckyf::Timestamp{1}, ckyf::DataHandle<int>(42));
  auto & picked = ckyf::pick_memory<GimbalFrame>(gimbal, chassis);
  EXPECT_EQ(*picked.at(ckyf::Timestamp{1})->get(), 42);
  auto & picked_ch = ckyf::pick_memory<ChassisState>(gimbal, chassis);
  picked_ch.put(ckyf::Timestamp{1}, ckyf::DataHandle<double>(1.5));
  EXPECT_DOUBLE_EQ(*picked_ch.at(ckyf::Timestamp{1})->get(), 1.5);
}

TEST(Memory, ModuleSeesGlobalBusReference)
{
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{2};
  ckyf::GlobalBus<int, GimbalFrame> & bus = gimbal;
  bus.put(ckyf::Timestamp{1}, ckyf::DataHandle<int>(8));
  EXPECT_EQ(*bus.at(ckyf::Timestamp{1})->get(), 8);
}

struct FakeApp : ckyf::Application<>
{};

struct FakeMod : ckyf::Module<FakeApp, ckyf::SelfTrigger>
{
  using Module::Module;
};

struct FakeStage : ckyf::Stage<FakeMod>
{
  using Stage::Stage;
};

TEST(Memory, CreateGlobalBusLazyAndSameObject)
{
  FakeApp app;
  auto & a = app.CreateGlobalBus<int, GimbalFrame>();
  a.put(ckyf::Timestamp{1}, ckyf::DataHandle<int>(7));
  FakeMod mod(app);
  auto & b = mod.CreateGlobalBus<int, GimbalFrame>();
  FakeStage stage(mod);
  auto & c = stage.CreateGlobalBus<int, GimbalFrame>();
  EXPECT_EQ(&a, &b);
  EXPECT_EQ(&b, &c);
  EXPECT_EQ(*c.at(ckyf::Timestamp{1})->get(), 7);
}

TEST(Memory, TwoApplicationsDoNotShareGlobal)
{
  FakeApp app1;
  FakeApp app2;
  app1.CreateGlobalBus<int, GimbalFrame>().put(
    ckyf::Timestamp{1}, ckyf::DataHandle<int>(1));
  app2.CreateGlobalBus<int, GimbalFrame>().put(
    ckyf::Timestamp{1}, ckyf::DataHandle<int>(2));
  EXPECT_EQ((*app1.CreateGlobalBus<int, GimbalFrame>().at(ckyf::Timestamp{1})->get()), 1);
  EXPECT_EQ((*app2.CreateGlobalBus<int, GimbalFrame>().at(ckyf::Timestamp{1})->get()), 2);
}

TEST(Memory, CreateLocalBusLazyAndSameObject)
{
  FakeApp app;
  FakeMod mod(app);
  auto & a = mod.CreateLocalBus<int, DetectFsm>();
  a.put(ckyf::DataHandle<int>(3));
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
  m1.CreateLocalBus<int, DetectFsm>().put(ckyf::DataHandle<int>(1));
  m2.CreateLocalBus<int, DetectFsm>().put(ckyf::DataHandle<int>(2));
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
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{2};
  gimbal.put(ckyf::Timestamp{1}, ckyf::DataHandle<int>(10));
  gimbal.put(ckyf::Timestamp{2}, ckyf::DataHandle<int>(20));
  gimbal.put(ckyf::Timestamp{3}, ckyf::DataHandle<int>(30));
  EXPECT_FALSE(gimbal.at(ckyf::Timestamp{1}).has_value());
  ASSERT_TRUE(gimbal.at(ckyf::Timestamp{2}).has_value());
  EXPECT_EQ(*gimbal.at(ckyf::Timestamp{2})->get(), 20);
  ASSERT_TRUE(gimbal.at(ckyf::Timestamp{3}).has_value());
  EXPECT_EQ(*gimbal.at(ckyf::Timestamp{3})->get(), 30);
}

TEST(Memory, GlobalEmptyHandlePutIgnored)
{
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{2};
  gimbal.put(ckyf::Timestamp{1}, ckyf::DataHandle<int>{});
  EXPECT_FALSE(gimbal.at(ckyf::Timestamp{1}).has_value());
}

TEST(Memory, LocalEmptyHandlePutClears)
{
  ckyf::LocalMemory<int, DetectFsm> fsm;
  fsm.put(ckyf::DataHandle<int>(5));
  ASSERT_NE(fsm.get(), nullptr);
  fsm.put(ckyf::DataHandle<int>{});
  EXPECT_EQ(fsm.get(), nullptr);
}

TEST(Memory, GlobalConcurrentPutAt)
{
  constexpr int kPuts = 20000;
  ckyf::GlobalMemory<int, GimbalFrame> gimbal{16};
  std::atomic<bool> writer_done{false};
  std::atomic<int> bad_reads{0};

  std::thread writer([&] {
    for (int i = 1; i <= kPuts; ++i) {
      gimbal.put(ckyf::Timestamp{i}, ckyf::DataHandle<int>(i * 2));
    }
    writer_done.store(true);
  });

  auto reader = [&] {
    while (!writer_done.load()) {
      for (int t = 1; t <= 64; ++t) {
        auto hit = gimbal.at(ckyf::Timestamp{t});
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
  ASSERT_TRUE(gimbal.at(ckyf::Timestamp{kPuts}).has_value());
  EXPECT_EQ(*gimbal.at(ckyf::Timestamp{kPuts})->get(), kPuts * 2);
}

TEST(Memory, GlobalLatestKeyOverwritesConcurrently)
{
  ckyf::GlobalMemory<int, GimbalFrame> latest{16};
  const ckyf::Timestamp key{0};
  std::atomic<bool> stop{false};
  std::atomic<int> bad_reads{0};

  std::thread writer([&] {
    for (int i = 1; i <= 20000; ++i) {
      latest.put(key, ckyf::DataHandle<int>(i));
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
