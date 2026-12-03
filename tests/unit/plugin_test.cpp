#include <string>
#include <type_traits>
#include <typeinfo>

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
  EXPECT_EQ(app.info().find("Module"), std::string::npos);
  EXPECT_EQ(app.info().find("Stage"), std::string::npos);
  {
    ModHost mod(app);
    Stg stage(mod);
    const std::string text = app.info();
    EXPECT_NE(text.find("Application"), std::string::npos);
    EXPECT_NE(text.find("Module"), std::string::npos);
    EXPECT_NE(text.find("Stage"), std::string::npos);
    EXPECT_NE(text.find(typeid(mod).name()), std::string::npos);
    EXPECT_NE(text.find(typeid(stage).name()), std::string::npos);
  }
  EXPECT_EQ(app.info().find("Module"), std::string::npos);
  EXPECT_EQ(app.info().find("Stage"), std::string::npos);
}

TEST(Plugin, TwoApplicationsDoNotShareChildren)
{
  struct ModA : refactor::Module<AppHost, refactor::SelfTrigger>
  {
    using Module::Module;
  };
  struct ModB : refactor::Module<AppHost, refactor::SelfTrigger>
  {
    using Module::Module;
  };

  AppHost a;
  AppHost b;
  ModA ma(a);
  ModB mb(b);
  const std::string ta = a.info();
  const std::string tb = b.info();
  EXPECT_NE(ta.find(typeid(ma).name()), std::string::npos);
  EXPECT_EQ(ta.find(typeid(mb).name()), std::string::npos);
  EXPECT_NE(tb.find(typeid(mb).name()), std::string::npos);
  EXPECT_EQ(tb.find(typeid(ma).name()), std::string::npos);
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
