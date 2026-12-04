#include <cstdint>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/memory/global_memory.hpp"
#include "tact/memory/local_memory.hpp"
#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "gtest/gtest.h"

namespace
{

struct PoseTopic {};
struct FsmTopic {};

using PoseBus = tact::GlobalBus<int, PoseTopic>;
using FsmBus = tact::LocalBus<int, FsmTopic>;

// --- 能力探测：句柄上有没有某个成员函数 --------------------------------------

template <typename H, typename = void>
struct has_put_global : std::false_type
{};
template <typename H>
struct has_put_global<
  H,
  std::void_t<decltype(std::declval<H &>().put(tact::Timestamp{}, 1))>> : std::true_type
{};

template <typename H, typename = void>
struct has_at : std::false_type
{};
template <typename H>
struct has_at<H, std::void_t<decltype(std::declval<const H &>().at(tact::Timestamp{}))>>
  : std::true_type
{};

template <typename H, typename = void>
struct has_latest : std::false_type
{};
template <typename H>
struct has_latest<H, std::void_t<decltype(std::declval<const H &>().latest())>> : std::true_type
{};

template <typename H, typename = void>
struct has_put_local : std::false_type
{};
template <typename H>
struct has_put_local<H, std::void_t<decltype(std::declval<H &>().put(1))>> : std::true_type
{};

template <typename H, typename = void>
struct has_get : std::false_type
{};
template <typename H>
struct has_get<H, std::void_t<decltype(std::declval<const H &>().get())>> : std::true_type
{};

// --- 权限：编译期事实 --------------------------------------------------------

static_assert(has_at<PoseBus::ReadOnly>::value, "ReadOnly 能读");
static_assert(has_latest<PoseBus::ReadOnly>::value, "ReadOnly 能读最新");
static_assert(!has_put_global<PoseBus::ReadOnly>::value, "ReadOnly 不能写");
static_assert(!has_at<PoseBus::WriteOnly>::value, "WriteOnly 不能读");
static_assert(!has_latest<PoseBus::WriteOnly>::value, "WriteOnly 不能读最新");
static_assert(has_put_global<PoseBus::WriteOnly>::value, "WriteOnly 能写");
static_assert(has_at<PoseBus::ReadWrite>::value, "ReadWrite 能读");
static_assert(has_latest<PoseBus::ReadWrite>::value, "ReadWrite 能读最新");
static_assert(has_put_global<PoseBus::ReadWrite>::value, "ReadWrite 能写");

static_assert(has_get<FsmBus::ReadOnly>::value, "Local ReadOnly 能读");
static_assert(!has_put_local<FsmBus::ReadOnly>::value, "Local ReadOnly 不能写");
static_assert(!has_get<FsmBus::WriteOnly>::value, "Local WriteOnly 不能读");
static_assert(has_put_local<FsmBus::WriteOnly>::value, "Local WriteOnly 能写");
static_assert(has_get<FsmBus::ReadWrite>::value, "Local ReadWrite 能读");
static_assert(has_put_local<FsmBus::ReadWrite>::value, "Local ReadWrite 能写");

// 读句柄可复制，写权限句柄只能移动
static_assert(std::is_copy_constructible_v<PoseBus::ReadOnly>);
static_assert(!std::is_copy_constructible_v<PoseBus::WriteOnly>);
static_assert(!std::is_copy_constructible_v<PoseBus::ReadWrite>);
static_assert(std::is_move_constructible_v<PoseBus::WriteOnly>);
static_assert(std::is_move_constructible_v<PoseBus::ReadWrite>);
static_assert(!std::is_copy_constructible_v<FsmBus::WriteOnly>);
static_assert(!std::is_copy_constructible_v<FsmBus::ReadWrite>);

// 只能降级，不能升级
static_assert(std::is_convertible_v<PoseBus::ReadWrite, PoseBus::ReadOnly>);
static_assert(!std::is_constructible_v<PoseBus::WriteOnly, PoseBus::ReadOnly>);
static_assert(!std::is_constructible_v<PoseBus::ReadWrite, PoseBus::ReadOnly>);
static_assert(!std::is_constructible_v<PoseBus::ReadWrite, PoseBus::WriteOnly>);
static_assert(!std::is_constructible_v<PoseBus &, PoseBus::ReadOnly>);

// const Bus 只能得到读句柄
static_assert(std::is_constructible_v<PoseBus::ReadOnly, const PoseBus &>);
static_assert(!std::is_constructible_v<PoseBus::WriteOnly, const PoseBus &>);
static_assert(!std::is_constructible_v<PoseBus::ReadWrite, const PoseBus &>);
static_assert(std::is_constructible_v<FsmBus::ReadOnly, const FsmBus &>);
static_assert(!std::is_constructible_v<FsmBus::WriteOnly, const FsmBus &>);

// 句柄只是一个指针，没有额外开销
static_assert(sizeof(PoseBus::ReadOnly) == sizeof(void *));
static_assert(sizeof(PoseBus::WriteOnly) == sizeof(void *));
static_assert(sizeof(PoseBus::ReadWrite) == sizeof(void *));
static_assert(sizeof(FsmBus::ReadOnly) == sizeof(void *));
static_assert(sizeof(FsmBus::WriteOnly) == sizeof(void *));
static_assert(sizeof(FsmBus::ReadWrite) == sizeof(void *));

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

int read_through_parameter(PoseBus::ReadOnly bus, std::int64_t t)
{
  auto hit = bus.at(tact::Timestamp{t});
  return hit ? *hit->get() : -1;
}

TEST(BusHandle, GlobalWriteOnlyThenReadOnlySeesIt)
{
  FakeApp app;
  auto & bus = app.CreateGlobalBus<int, PoseTopic>();
  PoseBus::WriteOnly writer(bus);
  PoseBus::ReadOnly reader(bus);

  writer.put(tact::Timestamp{1}, 42);
  writer.put(tact::Timestamp{2}, tact::DataHandle<int>(43));

  ASSERT_TRUE(reader.at(tact::Timestamp{1}).has_value());
  EXPECT_EQ(*reader.at(tact::Timestamp{1})->get(), 42);
  EXPECT_EQ(*reader.at(tact::Timestamp{2})->get(), 43);
  EXPECT_FALSE(reader.at(tact::Timestamp{3}).has_value());
  // 完整 Bus 与句柄看到的是同一份
  EXPECT_EQ(*bus.at(tact::Timestamp{1})->get(), 42);
}

TEST(BusHandle, GlobalLatestIsNewestSample)
{
  FakeApp app;
  auto & bus = app.CreateGlobalBus<int, PoseTopic>();
  PoseBus::ReadOnly reader(bus);
  EXPECT_EQ(reader.latest(), nullptr);
  EXPECT_EQ(bus.latest(), nullptr);
  EXPECT_THROW(reader.value(), std::logic_error);
  EXPECT_THROW(bus.value(), std::logic_error);

  bus.put(tact::Timestamp{1}, 42);
  ASSERT_NE(reader.latest(), nullptr);
  EXPECT_EQ(*reader.latest(), 42);
  EXPECT_EQ(reader.value(), 42);
  EXPECT_EQ(&reader.value(), bus.latest());

  bus.put(tact::Timestamp{2}, 43);
  EXPECT_EQ(reader.value(), 43);
  EXPECT_EQ(*bus.at(tact::Timestamp{1})->get(), 42);
}

TEST(BusHandle, GlobalReadWriteAndDowngrade)
{
  FakeApp app;
  auto & bus = app.CreateGlobalBus<int, PoseTopic>();
  PoseBus::ReadWrite rw(bus);
  rw.put(tact::Timestamp{5}, 7);
  EXPECT_EQ(*rw.at(tact::Timestamp{5})->get(), 7);

  PoseBus::ReadOnly down = rw;  // 降级
  EXPECT_EQ(*down.at(tact::Timestamp{5})->get(), 7);
  // 写句柄降级后原句柄仍可写
  rw.put(tact::Timestamp{6}, 8);
  EXPECT_EQ(*down.at(tact::Timestamp{6})->get(), 8);
}

TEST(BusHandle, FullBusDowngradesAtCallSite)
{
  FakeApp app;
  auto & bus = app.CreateGlobalBus<int, PoseTopic>();
  bus.put(tact::Timestamp{1}, 9);
  EXPECT_EQ(read_through_parameter(bus, 1), 9);
  EXPECT_EQ(read_through_parameter(bus, 2), -1);

  const PoseBus & const_bus = bus;
  EXPECT_EQ(read_through_parameter(const_bus, 1), 9);
}

TEST(BusHandle, WriteHandleMovesPermission)
{
  FakeApp app;
  auto & bus = app.CreateGlobalBus<int, PoseTopic>();
  PoseBus::WriteOnly first(bus);
  PoseBus::WriteOnly second(std::move(first));
  second.put(tact::Timestamp{1}, 11);
  EXPECT_EQ(*bus.at(tact::Timestamp{1})->get(), 11);

  PoseBus::WriteOnly third(bus);
  third = std::move(second);
  third.put(tact::Timestamp{2}, 12);
  EXPECT_EQ(*bus.at(tact::Timestamp{2})->get(), 12);
}

TEST(BusHandle, GlobalHandlesFromModuleAndProcess)
{
  FakeApp app;
  FakeMod mod(app);
  FakeProcess stage(mod);

  PoseBus::WriteOnly writer(mod.CreateGlobalBus<int, PoseTopic>());
  PoseBus::ReadOnly reader(stage.CreateGlobalBus<int, PoseTopic>());
  writer.put(tact::Timestamp{1}, 21);
  EXPECT_EQ(*reader.at(tact::Timestamp{1})->get(), 21);
}

TEST(BusHandle, LocalWriteOnlyThenReadOnlySeesIt)
{
  FakeApp app;
  FakeMod mod(app);
  auto & bus = mod.CreateLocalBus<int, FsmTopic>();
  FsmBus::WriteOnly writer(bus);
  FsmBus::ReadOnly reader(bus);

  EXPECT_EQ(reader.get(), nullptr);
  EXPECT_THROW(reader.value(), std::logic_error);
  EXPECT_EQ(reader.get_or(-1), -1);

  writer.put(5);
  ASSERT_NE(reader.get(), nullptr);
  EXPECT_EQ(*reader.get(), 5);
  EXPECT_EQ(reader.value(), 5);
  EXPECT_EQ(reader.get_or(-1), 5);

  writer.put(tact::DataHandle<int>(6));
  EXPECT_EQ(reader.value(), 6);
  EXPECT_EQ(bus.value(), 6);
}

TEST(BusHandle, LocalReadWriteAndDowngrade)
{
  FakeApp app;
  FakeMod mod(app);
  FsmBus::ReadWrite rw(mod.CreateLocalBus<int, FsmTopic>());
  rw.put(3);
  EXPECT_EQ(rw.value(), 3);
  EXPECT_EQ(rw.get_or(0), 3);

  FsmBus::ReadOnly down = rw;
  EXPECT_EQ(down.value(), 3);
  rw.put(4);
  EXPECT_EQ(down.value(), 4);
}

TEST(BusHandle, LocalHandlesFromProcess)
{
  FakeApp app;
  FakeMod mod(app);
  FakeProcess stage(mod);
  FsmBus::WriteOnly writer(stage.CreateLocalBus<int, FsmTopic>());
  FsmBus::ReadOnly reader(mod.CreateLocalBus<int, FsmTopic>());
  writer.put(8);
  EXPECT_EQ(reader.value(), 8);
}

}  // namespace
