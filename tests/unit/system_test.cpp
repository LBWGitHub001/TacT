#include <gtest/gtest.h>
#include "tact/tact.hpp"

namespace
{
using Host = tact::Application<>;

struct Driver : tact::Module<Host, tact::Timer<100>>
{
  using Module::Module;
  int starts = 0;
  void init() override { ++starts; }
};

struct Boot : tact::Initial<Host>
{
  using Initial::Initial;
};

TEST(System, MissingPortlessComponentPreventsInitialization)
{
  tact::System<Driver, Boot> app;
  Driver driver(app);
  try {
    app.init();
    FAIL() << "missing Boot accepted";
  } catch (const std::logic_error & e) {
    EXPECT_NE(std::string(e.what()).find("Boot"), std::string::npos);
  }
  EXPECT_EQ(driver.starts, 0);
  Boot boot(app);
  app.init();
  EXPECT_EQ(driver.starts, 1);
}

TEST(System, UndeclaredChildAndDuplicateAreRejected)
{
  tact::System<Driver> app;
  Driver first(app);
  {
    Boot extra(app);
    EXPECT_THROW(app.init(), std::logic_error);
  }
  {
    Driver extra(app);
    EXPECT_THROW(app.init(), std::logic_error);
  }
  EXPECT_NO_THROW(app.init());
}

TEST(System, MultiplicityAndOrderAreLocalToEachInstance)
{
  tact::System<Driver, Driver, Boot> a, b;
  Boot boot_a(a), boot_b(b);
  Driver first(a), second(a), other(b);
  EXPECT_NO_THROW(a.init());
  EXPECT_THROW(b.init(), std::logic_error);
  Driver last(b);
  EXPECT_NO_THROW(b.init());
}

TEST(System, RechecksAssemblyBeforeStartingThreads)
{
  tact::System<Driver> app;
  {
    Driver worker(app);
    app.init();
  }
  app.request_stop();
  EXPECT_THROW(app.spin(), std::logic_error);
}
}  // namespace
