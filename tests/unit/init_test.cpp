#include <stdexcept>
#include <string>

#include "tact/component/initial.hpp"
#include "tact/component/module.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/memory/memory.hpp"
#include "gtest/gtest.h"

namespace
{

struct Seed
{};

struct App : tact::Application<>
{};

struct SeedInit : tact::Initial<App>
{
  using Initial::Initial;

  void init() override { this->init_memory<int, Seed>(7); }
};

struct Consumer : tact::Module<App, tact::SelfTrigger>
{
  using Module::Module;

  void init() override
  {
    bus_ = &this->GlobalAccess::CreateGlobalBus<int, Seed>();
  }

  void run() override { ++runs; }

  tact::GlobalBus<int, Seed> * bus_ = nullptr;
  int runs = 0;
};

TEST(Init, SpinOnceBeforeInitThrows)
{
  App app;
  Consumer cons(app);
  EXPECT_THROW(app.spin_once(), std::logic_error);
  try {
    app.spin_once();
  } catch (const std::logic_error & e) {
    EXPECT_EQ(std::string(e.what()), "必须先 Application::init()");
  }
}

TEST(Init, ModuleSpinOnceBeforeInitThrows)
{
  App app;
  Consumer cons(app);
  EXPECT_THROW(cons.spin_once(), std::logic_error);
}

TEST(Init, SpinBeforeInitThrows)
{
  App app;
  Consumer cons(app);
  EXPECT_THROW(app.spin(), std::logic_error);
}

TEST(Init, AfterInitSpinOnceRuns)
{
  App app;
  SeedInit seed(app);
  Consumer cons(app);
  app.init();
  EXPECT_EQ(cons.bus_->value(), 7);
  app.spin_once();
  EXPECT_EQ(cons.runs, 1);
}

TEST(Init, InitIsIdempotent)
{
  App app;
  SeedInit seed(app);
  Consumer cons(app);
  app.init();
  app.init();
  EXPECT_EQ(cons.bus_->value(), 7);
}

TEST(Init, InitMemorySeedsTimestampZero)
{
  App app;
  SeedInit seed(app);
  app.init();
  auto handle = app.CreateGlobalBus<int, Seed>().at(tact::Timestamp{0});
  ASSERT_TRUE(handle.has_value());
  EXPECT_EQ(*handle->get(), 7);
}

}  // namespace
