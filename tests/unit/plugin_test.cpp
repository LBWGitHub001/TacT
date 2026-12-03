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

using OnlyMemory = ckyf::Plugin<
  ckyf::Highest,
  ckyf::layer::Application,
  ckyf::enable_memory<ckyf::Global>>;

TEST(Plugin, OnlyMemoryHasMemoryCapability)
{
  static_assert(std::is_base_of_v<ckyf::IPlugin, OnlyMemory>, "");
  static_assert(std::is_base_of_v<ckyf::enable_memory<ckyf::Global>, OnlyMemory>, "");
  static_assert(!std::is_base_of_v<ckyf::bus_capability<ckyf::Global>, OnlyMemory>, "");
  static_assert(!std::is_base_of_v<ckyf::bus_capability<ckyf::Local>, OnlyMemory>, "");
  OnlyMemory host;
  auto & bus = host.memory<int, Gimbal>();
  bus.put(ckyf::Timestamp{1}, ckyf::DataHandle<int>(4));
  EXPECT_EQ(*bus.at(ckyf::Timestamp{1})->get(), 4);
}

struct AppHost : ckyf::Application<>
{};

using Mod = ckyf::Module<AppHost, ckyf::SelfTrigger>;

TEST(Plugin, ModuleLayerHasFourCapabilities)
{
  static_assert(std::is_base_of_v<ckyf::IPlugin, Mod>, "");
  static_assert(std::is_base_of_v<ckyf::enable_trigger<Mod, ckyf::SelfTrigger>, Mod>, "");
  static_assert(std::is_base_of_v<ckyf::enable_port<>, Mod>, "");
  static_assert(std::is_base_of_v<ckyf::enable_memory<ckyf::Local>, Mod>, "");
  static_assert(std::is_base_of_v<ckyf::bus_capability<ckyf::Global>, Mod>, "");
  static_assert(std::is_base_of_v<ckyf::bus_capability<ckyf::Local>, Mod>, "");
  static_assert(std::is_same_v<typename Mod::LayerType, ckyf::layer::Module>, "");
  static_assert(std::is_same_v<typename Mod::ParentType, AppHost>, "");
}

TEST(Plugin, ApplicationHasGlobalBusNotLocal)
{
  static_assert(std::is_base_of_v<ckyf::enable_memory<ckyf::Global>, AppHost>, "");
  static_assert(std::is_base_of_v<ckyf::bus_capability<ckyf::Global>, AppHost>, "");
  static_assert(std::is_base_of_v<ckyf::enable_wire, AppHost>, "");
  static_assert(!std::is_base_of_v<ckyf::bus_capability<ckyf::Local>, AppHost>, "");
  static_assert(!std::is_base_of_v<ckyf::enable_memory<ckyf::Local>, AppHost>, "");
  static_assert(std::is_same_v<typename AppHost::LayerType, ckyf::layer::Application>, "");
  static_assert(std::is_same_v<typename AppHost::ParentType, ckyf::Highest>, "");
}

struct ModHost : ckyf::Module<AppHost, ckyf::SelfTrigger>
{
  using Module::Module;
};

using Stg = ckyf::Stage<ModHost>;

TEST(Plugin, StageLayerOnlyBus)
{
  static_assert(std::is_base_of_v<ckyf::IPlugin, Stg>, "");
  static_assert(std::is_base_of_v<ckyf::bus_capability<ckyf::Global>, Stg>, "");
  static_assert(std::is_base_of_v<ckyf::bus_capability<ckyf::Local>, Stg>, "");
  static_assert(!std::is_base_of_v<ckyf::enable_memory<ckyf::Local>, Stg>, "");
  static_assert(!std::is_base_of_v<ckyf::enable_memory<ckyf::Global>, Stg>, "");
  static_assert(!std::is_base_of_v<ckyf::SelfTrigger, Stg>, "");
  static_assert(std::is_same_v<typename Stg::LayerType, ckyf::layer::Stage>, "");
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
  EXPECT_EQ(app.struct_info().find("Module"), std::string::npos);
  EXPECT_EQ(app.struct_info().find("Stage"), std::string::npos);
  {
    ModHost mod(app);
    Stg stage(mod);
    const std::string readable = app.struct_info();
    const std::string symbol = app.struct_symbol();
    EXPECT_NE(readable.find("Application"), std::string::npos);
    EXPECT_NE(readable.find("Module"), std::string::npos);
    EXPECT_NE(readable.find("Stage"), std::string::npos);
    EXPECT_NE(symbol.find(typeid(mod).name()), std::string::npos);
    EXPECT_NE(symbol.find(typeid(stage).name()), std::string::npos);
  }
  EXPECT_EQ(app.struct_info().find("Module"), std::string::npos);
  EXPECT_EQ(app.struct_info().find("Stage"), std::string::npos);
}

TEST(Plugin, TwoApplicationsDoNotShareChildren)
{
  struct ModA : ckyf::Module<AppHost, ckyf::SelfTrigger>
  {
    using Module::Module;
  };
  struct ModB : ckyf::Module<AppHost, ckyf::SelfTrigger>
  {
    using Module::Module;
  };

  AppHost a;
  AppHost b;
  ModA ma(a);
  ModB mb(b);
  const std::string ta = a.struct_symbol();
  const std::string tb = b.struct_symbol();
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
  l1.put(ckyf::DataHandle<int>(9));
  EXPECT_EQ(*l2.get(), 9);
}

}  // namespace
