#include <string>
#include <type_traits>
#include <typeinfo>

#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/core/plugin/enable_port.hpp"
#include "tact/core/plugin/enable_thread.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/memory/memory.hpp"
#include "gtest/gtest.h"

namespace
{

struct Gimbal {};
struct Fsm {};

using OnlyMemory = tact::Plugin<
  tact::Highest,
  tact::layer::Application,
  tact::enable_memory<tact::Global>>;

TEST(Plugin, OnlyMemoryHasMemoryCapability)
{
  static_assert(std::is_base_of_v<tact::IPlugin, OnlyMemory>, "");
  static_assert(std::is_base_of_v<tact::enable_memory<tact::Global>, OnlyMemory>, "");
  static_assert(!std::is_base_of_v<tact::bus_capability<tact::Global>, OnlyMemory>, "");
  static_assert(!std::is_base_of_v<tact::bus_capability<tact::Local>, OnlyMemory>, "");
  OnlyMemory host;
  auto & bus = host.memory<int, Gimbal>();
  bus.put(tact::Timestamp{1}, tact::DataHandle<int>(4));
  EXPECT_EQ(*bus.at(tact::Timestamp{1})->get(), 4);
}

struct AppHost : tact::Application<>
{};

using Mod = tact::Module<AppHost, tact::SelfTrigger>;

TEST(Plugin, ModuleLayerHasFourCapabilities)
{
  static_assert(std::is_base_of_v<tact::IPlugin, Mod>, "");
  static_assert(std::is_base_of_v<tact::enable_trigger<Mod, tact::SelfTrigger>, Mod>, "");
  static_assert(std::is_base_of_v<tact::enable_port<>, Mod>, "");
  static_assert(std::is_base_of_v<tact::enable_memory<tact::Local>, Mod>, "");
  static_assert(std::is_base_of_v<tact::bus_capability<tact::Global>, Mod>, "");
  static_assert(std::is_base_of_v<tact::bus_capability<tact::Local>, Mod>, "");
  static_assert(std::is_base_of_v<tact::enable_thread, Mod>, "");
  static_assert(std::is_same_v<typename Mod::LayerType, tact::layer::Module>, "");
  static_assert(std::is_same_v<typename Mod::ParentType, AppHost>, "");
}

TEST(Plugin, ApplicationHasGlobalBusNotLocal)
{
  static_assert(std::is_base_of_v<tact::enable_memory<tact::Global>, AppHost>, "");
  static_assert(std::is_base_of_v<tact::bus_capability<tact::Global>, AppHost>, "");
  static_assert(std::is_base_of_v<tact::enable_wire, AppHost>, "");
  static_assert(!std::is_base_of_v<tact::bus_capability<tact::Local>, AppHost>, "");
  static_assert(!std::is_base_of_v<tact::enable_memory<tact::Local>, AppHost>, "");
  static_assert(std::is_same_v<typename AppHost::LayerType, tact::layer::Application>, "");
  static_assert(std::is_same_v<typename AppHost::ParentType, tact::Highest>, "");
}

struct ModHost : tact::Module<AppHost, tact::SelfTrigger>
{
  using Module::Module;
};

using Stg = tact::Process<ModHost>;

TEST(Plugin, ProcessLayerOnlyBus)
{
  static_assert(std::is_base_of_v<tact::IPlugin, Stg>, "");
  static_assert(std::is_base_of_v<tact::bus_capability<tact::Global>, Stg>, "");
  static_assert(std::is_base_of_v<tact::bus_capability<tact::Local>, Stg>, "");
  static_assert(!std::is_base_of_v<tact::enable_memory<tact::Local>, Stg>, "");
  static_assert(!std::is_base_of_v<tact::enable_memory<tact::Global>, Stg>, "");
  static_assert(!std::is_base_of_v<tact::SelfTrigger, Stg>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, Stg>, "");
  static_assert(std::is_same_v<typename Stg::LayerType, tact::layer::Process>, "");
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
  EXPECT_EQ(app.struct_info().find("Process"), std::string::npos);
  {
    ModHost mod(app);
    Stg stage(mod);
    const std::string readable = app.struct_info();
    const std::string symbol = app.struct_symbol();
    EXPECT_NE(readable.find("Application"), std::string::npos);
    EXPECT_NE(readable.find("Module"), std::string::npos);
    EXPECT_NE(readable.find("Process"), std::string::npos);
    EXPECT_NE(symbol.find(typeid(mod).name()), std::string::npos);
    EXPECT_NE(symbol.find(typeid(stage).name()), std::string::npos);
  }
  EXPECT_EQ(app.struct_info().find("Module"), std::string::npos);
  EXPECT_EQ(app.struct_info().find("Process"), std::string::npos);
}

TEST(Plugin, TwoApplicationsDoNotShareChildren)
{
  struct ModA : tact::Module<AppHost, tact::SelfTrigger>
  {
    using Module::Module;
  };
  struct ModB : tact::Module<AppHost, tact::SelfTrigger>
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

TEST(Plugin, ProcessHasNoThreadCapability)
{
  using Proc = tact::Process<ModHost>;
  static_assert(!std::is_base_of_v<tact::enable_thread, Proc>, "");
  static_assert(!std::is_base_of_v<tact::thread_capability, Proc>, "");
  AppHost app;
  ModHost mod(app);
  Proc proc(mod);
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Process\""), std::string::npos);
  EXPECT_NE(view.find("\"capabilities\": [\"bus.global\", \"bus.local\"]"), std::string::npos);
}

TEST(Plugin, SelfTriggerModuleViewHasThread)
{
  AppHost app;
  ModHost mod(app);
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"thread\""), std::string::npos);
}

TEST(Plugin, ProcessSharesParentSlots)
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
  l1.put(tact::DataHandle<int>(9));
  EXPECT_EQ(*l2.get(), 9);
}

}  // namespace
