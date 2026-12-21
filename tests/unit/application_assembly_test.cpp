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

TEST(ApplicationAssembly, MissingPortlessComponentPreventsInitialization)
{
  tact::ManualApplication<Driver, Boot> app;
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

TEST(ApplicationAssembly, UndeclaredChildAndDuplicateAreRejected)
{
  tact::ManualApplication<Driver> app;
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

TEST(ApplicationAssembly, MultiplicityAndOrderAreLocalToEachInstance)
{
  tact::ManualApplication<Driver, Driver, Boot> a, b;
  Boot boot_a(a), boot_b(b);
  Driver first(a), second(a), other(b);
  EXPECT_NO_THROW(a.init());
  EXPECT_THROW(b.init(), std::logic_error);
  Driver last(b);
  EXPECT_NO_THROW(b.init());
}

TEST(ApplicationAssembly, RechecksAssemblyBeforeStartingThreads)
{
  tact::ManualApplication<Driver> app;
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

TEST(ApplicationAssembly, AutomaticDependencyOrderAndIsolation)
{
  using App = tact::Application<Client, Middle, Driver>;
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

TEST(ApplicationAssembly, DerivedAppAndTypedArguments)
{
  struct App : tact::Application<Driver, Configured>
  {
    App() : Application(tact::componentArgs<Configured>(42, "gain")) {}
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
TEST(ApplicationAssembly, ConstructionAndDestructionRespectDependencies)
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
    tact::Application<User, Owner> app(tact::componentArgs<Owner>(&trace));
    EXPECT_EQ(trace, "OU");
  }
  EXPECT_EQ(trace, "OUuo");
}
}  // namespace

namespace
{
struct Trace : tact::Application<>
{
  std::string events;
};

struct Producer : tact::Module<Trace, tact::Timer<1>, tact::OutPort<int, "Start">>
{
  explicit Producer(Trace & host) : Module(host) { host.events += "P"; }
  void init() override { parent().events += "p"; }
};

struct Relay : tact::Module<Trace, tact::Listen<"Start">, tact::InPort<int, "Start">,
                            tact::OutPort<int, "End">>
{
  explicit Relay(Trace & host) : Module(host) { host.events += "R"; }
  void init() override { parent().events += "r"; }
};

struct Sink : tact::Module<Trace, tact::Timer<1>, tact::InPort<int, "End">>
{
  explicit Sink(Trace & host) : Module(host) { host.events += "S"; }
  void init() override { parent().events += "s"; }
};

TEST(ApplicationAssembly, ReversedInputListUsesDataflowEvenForPolledPorts)
{
  tact::Application<Sink, Relay, Producer> app;
  EXPECT_EQ(app.events, "PRS");
  app.init();
  EXPECT_EQ(app.events, "PRSprs");
}

TEST(ApplicationAssembly, ExplicitLifetimeDependencyOverridesPortPreference)
{
  struct Source : tact::Module<Trace, tact::Timer<1>, tact::OutPort<int, "End">,
                               tact::Depends<Sink>>
  {
    explicit Source(Trace & host) : Module(host) { host.events += "P"; }
  };
  tact::Application<Source, Sink> app;
  EXPECT_EQ(app.events, "SP");
  app.init();
  EXPECT_EQ(&app.getComponent<Source>().getComponent<Sink>(), &app.getComponent<Sink>());
}

TEST(ApplicationAssembly, FeedbackWithTimerDoesNotFormConstructionCycle)
{
  struct Tick : tact::Module<Trace, tact::Timer<1>, tact::OutPort<int, "Start">,
                             tact::InPort<int, "End">>
  {
    explicit Tick(Trace & host) : Module(host) { host.events += "T"; }
  };
  tact::Application<Tick, Relay> app;
  EXPECT_EQ(app.events, "TR");
  EXPECT_NO_THROW(app.init());
}

TEST(ApplicationAssembly, LegacyMixinRootStillWorks)
{
  struct Options { int limit = 5; };
  tact::Application<Options> root;
  EXPECT_EQ(root.limit, 5);
  EXPECT_NO_THROW(root.init());
}
}  // namespace
