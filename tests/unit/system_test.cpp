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
  tact::ManualSystem<Driver, Boot> app;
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
  tact::ManualSystem<Driver> app;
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
  tact::ManualSystem<Driver, Driver, Boot> a, b;
  Boot boot_a(a), boot_b(b);
  Driver first(a), second(a), other(b);
  EXPECT_NO_THROW(a.init());
  EXPECT_THROW(b.init(), std::logic_error);
  Driver last(b);
  EXPECT_NO_THROW(b.init());
}

TEST(System, RechecksAssemblyBeforeStartingThreads)
{
  tact::ManualSystem<Driver> app;
  {
    Driver worker(app);
    app.init();
  }
  app.request_stop();
  EXPECT_THROW(app.spin(), std::logic_error);
}
}  // namespace

namespace
{
struct Middle : tact::Module<Host, tact::Timer<100>, tact::Depends<Driver>>
{
  using Module::Module;
  bool started = false;
  void init() override { started = getComponent<Driver>().starts == 1; }
};

struct Client : tact::Module<Host, tact::Timer<100>, tact::Depends<Middle, Driver>>
{
  using Module::Module;
  bool ready = false;
  void init() override { ready = getComponent<Middle>().started; }
};

TEST(System, AutomaticDependencyOrderAndIsolation)
{
  using App = tact::System<Client, Middle, Driver>;
  App a, b;
  a.init();
  EXPECT_TRUE(a.getComponent<Client>().ready);
  EXPECT_EQ(b.getComponent<Driver>().starts, 0);
  EXPECT_NE(&a.getComponent<Driver>(), &b.getComponent<Driver>());
  const App & view = a;
  static_assert(std::is_same_v<decltype(view.getComponent<Client>()), const Client &>);
  EXPECT_EQ(&view.getComponent<Client>().getComponent<Driver>(), &a.getComponent<Driver>());
  EXPECT_EQ(&a.getComponent<Middle>().getComponent<Driver>(), &a.getComponent<Driver>());
}

struct Configured : tact::Initial<Host>
{
  Configured(Host & host, int number, std::string text)
    : Initial(host), number(number), text(std::move(text)) {}
  int number;
  std::string text;
};

TEST(System, DerivedAppAndTypedArguments)
{
  struct App : tact::System<Driver, Configured>
  {
    App() : System(tact::componentArgs<Configured>(42, "gain")) {}
    int application_state = 3;
  };
  App app;
  app.init();
  EXPECT_EQ(app.getComponent<Configured>().number, 42);
  EXPECT_EQ(app.getComponent<Configured>().text, "gain");
  EXPECT_EQ(app.getComponent<Driver>().starts, 1);
  EXPECT_EQ(app.application_state, 3);
}
}  // namespace

namespace
{
TEST(System, ConstructionAndDestructionRespectDependencies)
{
  struct TraceHost : tact::Application<>
  {
    std::string * trace = nullptr;
  };
  struct Owner : tact::Initial<TraceHost>
  {
    Owner(TraceHost & h, std::string * trace) : Initial(h)
    {
      h.trace = trace;
      *trace += "O";
    }
    ~Owner() override { *parent().trace += "o"; }
  };
  struct User : tact::Module<TraceHost, tact::Timer<1>, tact::Depends<Owner>>
  {
    explicit User(TraceHost & h) : Module(h) { if (h.trace) *h.trace += "U"; }
    ~User() override { *getComponent<Owner>().parent().trace += "u"; }
  };
  std::string trace;
  {
    tact::System<User, Owner> app(tact::componentArgs<Owner>(&trace));
    EXPECT_EQ(trace, "OU");
  }
  EXPECT_EQ(trace, "OUuo");
}
}  // namespace
