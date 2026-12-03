#include <type_traits>

#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/module/module.hpp"
#include "framework/plugin/enable_port.hpp"
#include "framework/plugin/plugin.hpp"
#include "gtest/gtest.h"

namespace
{

struct Gimbal {};
struct Fsm {};

using OnlyMemory = refactor::Plugin<
  refactor::Highest,
  refactor::layer::Application,
  refactor::enable_memory<refactor::Global>>;

TEST(Plugin, OnlyMemoryHasMemoryCapability)
{
  static_assert(std::is_base_of_v<refactor::IPlugin, OnlyMemory>, "");
  static_assert(std::is_base_of_v<refactor::enable_memory<refactor::Global>, OnlyMemory>, "");
  static_assert(!std::is_base_of_v<refactor::bus_capability<refactor::Global>, OnlyMemory>, "");
  static_assert(!std::is_base_of_v<refactor::bus_capability<refactor::Local>, OnlyMemory>, "");
  OnlyMemory host;
  auto & bus = host.memory<int, Gimbal>();
  bus.put(refactor::Timestamp{1}, refactor::DataHandle<int>(4));
  EXPECT_EQ(*bus.at(refactor::Timestamp{1})->get(), 4);
}

struct AppHost : refactor::Application<>
{};

using Mod = refactor::Module<AppHost, refactor::SelfTrigger>;

TEST(Plugin, ModuleLayerHasFourCapabilities)
{
  static_assert(std::is_base_of_v<refactor::IPlugin, Mod>, "");
  static_assert(std::is_base_of_v<refactor::enable_trigger<Mod, refactor::SelfTrigger>, Mod>, "");
  static_assert(std::is_base_of_v<refactor::enable_port<>, Mod>, "");
  static_assert(std::is_base_of_v<refactor::enable_memory<refactor::Local>, Mod>, "");
  static_assert(std::is_base_of_v<refactor::bus_capability<refactor::Global>, Mod>, "");
  static_assert(std::is_base_of_v<refactor::bus_capability<refactor::Local>, Mod>, "");
  static_assert(std::is_same_v<typename Mod::LayerType, refactor::layer::Module>, "");
  static_assert(std::is_same_v<typename Mod::ParentType, AppHost>, "");
}

TEST(Plugin, ApplicationHasGlobalBusNotLocal)
{
  static_assert(std::is_base_of_v<refactor::enable_memory<refactor::Global>, AppHost>, "");
  static_assert(std::is_base_of_v<refactor::bus_capability<refactor::Global>, AppHost>, "");
  static_assert(std::is_base_of_v<refactor::enable_wire, AppHost>, "");
  static_assert(!std::is_base_of_v<refactor::bus_capability<refactor::Local>, AppHost>, "");
  static_assert(!std::is_base_of_v<refactor::enable_memory<refactor::Local>, AppHost>, "");
  static_assert(std::is_same_v<typename AppHost::LayerType, refactor::layer::Application>, "");
  static_assert(std::is_same_v<typename AppHost::ParentType, refactor::Highest>, "");
}

struct ModHost : refactor::Module<AppHost, refactor::SelfTrigger>
{
  using Module::Module;
};

using Stg = refactor::Stage<ModHost>;

TEST(Plugin, StageLayerOnlyBus)
{
  static_assert(std::is_base_of_v<refactor::IPlugin, Stg>, "");
  static_assert(std::is_base_of_v<refactor::bus_capability<refactor::Global>, Stg>, "");
  static_assert(std::is_base_of_v<refactor::bus_capability<refactor::Local>, Stg>, "");
  static_assert(!std::is_base_of_v<refactor::enable_memory<refactor::Local>, Stg>, "");
  static_assert(!std::is_base_of_v<refactor::enable_memory<refactor::Global>, Stg>, "");
  static_assert(!std::is_base_of_v<refactor::SelfTrigger, Stg>, "");
  static_assert(std::is_same_v<typename Stg::LayerType, refactor::layer::Stage>, "");
  static_assert(std::is_same_v<typename Stg::ParentType, ModHost>, "");
}

TEST(Plugin, ParentChainAndHighest)
{
  AppHost app;
  ModHost mod(app);
  Stg stage(mod);
  EXPECT_EQ(&mod.parent(), &app);
  EXPECT_EQ(&stage.parent(), &mod);
  EXPECT_EQ(static_cast<void *>(&mod.highest()), static_cast<void *>(&app));
  EXPECT_EQ(static_cast<void *>(&stage.highest()), static_cast<void *>(&app));
  EXPECT_EQ(static_cast<void *>(&app.highest()), static_cast<void *>(&app));
}

TEST(Plugin, RegistersChildrenOnParent)
{
  AppHost app;
  EXPECT_TRUE(app.children().empty());
  EXPECT_EQ(app.parent_plugin(), nullptr);
  {
    ModHost mod(app);
    ASSERT_EQ(app.children().size(), 1u);
    EXPECT_EQ(app.children()[0], static_cast<refactor::IPlugin *>(&mod));
    EXPECT_EQ(mod.parent_plugin(), static_cast<refactor::IPlugin *>(&app));

    Stg stage(mod);
    ASSERT_EQ(mod.children().size(), 1u);
    EXPECT_EQ(mod.children()[0], static_cast<refactor::IPlugin *>(&stage));
    EXPECT_EQ(stage.parent_plugin(), static_cast<refactor::IPlugin *>(&mod));
    EXPECT_EQ(app.children().size(), 1u);
  }
  EXPECT_TRUE(app.children().empty());
}

TEST(Plugin, TwoApplicationsDoNotShareChildren)
{
  AppHost a;
  AppHost b;
  ModHost ma(a);
  ModHost mb(b);
  ASSERT_EQ(a.children().size(), 1u);
  ASSERT_EQ(b.children().size(), 1u);
  EXPECT_EQ(a.children()[0], static_cast<refactor::IPlugin *>(&ma));
  EXPECT_EQ(b.children()[0], static_cast<refactor::IPlugin *>(&mb));
}

TEST(Plugin, StageSharesParentSlots)
{
  AppHost app;
  ModHost mod(app);
  Stg stage(mod);
  auto & g1 = app.CreateGlobalBus<int, Gimbal>();
  auto & g2 = stage.CreateGlobalBus<int, Gimbal>();
  EXPECT_EQ(&g1, &g2);
  auto & l1 = mod.CreateLocalBus<int, Fsm>();
  auto & l2 = stage.CreateLocalBus<int, Fsm>();
  EXPECT_EQ(&l1, &l2);
  l1.put(refactor::DataHandle<int>(9));
  EXPECT_EQ(*l2.get(), 9);
}

}  // namespace
