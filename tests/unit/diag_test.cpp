#include <gtest/gtest.h>

#include "tact/component/application.hpp"
#include "tact/component/module.hpp"
#include "tact/core/check/check_application.hpp"
#include "tact/core/diag/catalog.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/diag/runtime_stats.hpp"
#include "tact/memory/memory.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "tact/trigger/timer.hpp"

TEST(Diagnostics, CatalogHasSixtyEightEntries)
{
  EXPECT_EQ(tact::diag::kCatalogSize, 69u);
  EXPECT_NE(tact::diag::find("TACT-E1005"), nullptr);
  EXPECT_NE(tact::diag::find("TACT-W1011"), nullptr);
  EXPECT_EQ(tact::diag::find("TACT-E0000"), nullptr);
}

TEST(Diagnostics, FormatContainsCode)
{
  const std::string text = tact::diag::format(tact::diag::E4009, "句柄未绑定", "imu");
  EXPECT_NE(text.find("[TACT-E4009]"), std::string::npos);
  EXPECT_NE(text.find("imu"), std::string::npos);
}

TEST(Diagnostics, UnboundHandleIsE4009)
{
  tact::GlobalRead<int, "X"> handle;
  EXPECT_THROW(
    {
      try {
        (void)handle.value();
      } catch (const std::logic_error & e) {
        EXPECT_NE(std::string(e.what()).find("TACT-E4009"), std::string::npos);
        throw;
      }
    },
    std::logic_error);
}

TEST(Diagnostics, RuntimeSkipCount)
{
  tact::diag::RuntimeStats stats;
  stats.on_consume(0, 10);
  stats.on_consume(10, 15);
#if TACT_RUNTIME_STATS
  EXPECT_EQ(stats.consume_count.load(), 2u);
  EXPECT_EQ(stats.skip_count.load(), 4u);
#else
  EXPECT_EQ(stats.consume_count.load(), 0u);
#endif
}

struct MoveOnly
{
  MoveOnly() = delete;
  explicit MoveOnly(int value) : value(value) {}
  MoveOnly(MoveOnly &&) = default;
  MoveOnly & operator=(MoveOnly &&) = default;
  int value = 0;
};

struct Host : tact::Application<>
{};

struct Src : tact::Module<Host, tact::SelfTrigger, tact::OutPort<MoveOnly, "M">>
{
  using Module::Module;
};

struct Dst : tact::Module<Host, tact::SelfTrigger, tact::InPort<MoveOnly, "M">>
{
  using Module::Module;
};

TEST(Diagnostics, CheckApplicationTypeOnlyPayload)
{
  static_assert(tact::check_application<Src, Dst>());
}

TEST(Diagnostics, EmptySlotIsNotE4007)
{
  Host host;
  Src src(host);
  Dst dst(host);
  host.init();
  tact::GlobalWrite<int, "G"> writer;
  tact::GlobalRead<int, "G"> reader;
  src.InitBus(writer, reader);
  EXPECT_THROW(
    {
      try {
        (void)reader.value();
      } catch (const std::logic_error & e) {
        EXPECT_EQ(std::string(e.what()).find("TACT-E4007"), std::string::npos);
        throw;
      }
    },
    std::logic_error);
}

TEST(Diagnostics, WorkerExceptionIsRethrown)
{
  struct Boom : tact::Module<Host, tact::SelfTrigger>
  {
    using Module::Module;
    void run() override { throw std::runtime_error("boom-run"); }
  };

  Host host;
  Boom boom(host);
  host.init();
  EXPECT_THROW(host.spin(), std::runtime_error);
}


namespace
{
struct Ping : tact::Module<Host, tact::Listen<"Pong">, tact::InPort<int, "Pong">,
                           tact::OutPort<int, "Ping">>
{
  using Module::Module;
  static constexpr bool initial_event = true;
  bool seed = false;
  void init() override { if (seed) send<"Ping">(1); }
};

struct Pong : tact::Module<Host, tact::Listen<"Ping">, tact::InPort<int, "Ping">,
                           tact::OutPort<int, "Pong">>
{
  using Module::Module;
};

TEST(Diagnostics, ActualCycleNeedsRealSeed)
{
  static_assert(tact::check_application<Ping, Pong>());
  Host app;
  Ping a(app);
  Pong b(app);
  try {
    app.init();
    FAIL() << "unseeded cycle accepted";
  } catch (const std::logic_error & e) {
    EXPECT_NE(std::string(e.what()).find("TACT-E6001"), std::string::npos);
  }
}

TEST(Diagnostics, InitialSendBreaksCycle)
{
  Host app;
  Ping a(app);
  Pong b(app);
  a.seed = true;
  app.init();
  ASSERT_NE(b.get<"Ping">(), nullptr);
  EXPECT_EQ(*b.get<"Ping">(), 1);
}

TEST(Diagnostics, ExternalSourceIsUnverified)
{
  Host app;
  Ping a(app);
  Pong b(app);
  a.external_event_source = true;
  app.init();
  EXPECT_TRUE(app.startup_unverified());
}

TEST(Diagnostics, TimerBudgetAndExemption)
{
  using namespace std::chrono_literals;
  Host app;
  tact::Module<Host, tact::Timer<1>> timer(app);
  app.diagnostics.min_period = 2ms;
  app.diagnostics.escalate.insert(tact::diag::W1004);
#if defined(TACT_DIAGNOSTICS_STRICT)
  EXPECT_THROW(app.init(), std::logic_error);
#elif defined(TACT_DIAGNOSTICS_OFF)
  EXPECT_NO_THROW(app.init());
#else
  testing::internal::CaptureStderr();
  app.init();
  EXPECT_NE(testing::internal::GetCapturedStderr().find("TACT-W1004"), std::string::npos);
#endif
  Host other;
  tact::Module<Host, tact::Timer<1>> exempt(other);
  other.diagnostics.min_period = 2ms;
  exempt.diagnostics.suppress.insert(tact::diag::W1004);
  EXPECT_NO_THROW(other.init());
}
}  // namespace

TEST(Diagnostics, ThreadCountAndShutdownBudgets)
{
  using namespace std::chrono_literals;
  struct SlowExit : tact::Module<Host, tact::Timer<1>>
  {
    using Module::Module;
    void run() override
    {
      parent().request_stop();
      std::this_thread::sleep_for(100ms);
    }
  };
  Host app;
  SlowExit worker(app);
  tact::Module<Host, tact::Timer<1000>> idle(app);
  app.diagnostics.max_threads = 1;
  app.diagnostics.shutdown_budget = 2ms;
  app.diagnostics.escalate.insert(tact::diag::W2002);
  testing::internal::CaptureStderr();
  app.init();
  app.spin();
  const auto log = testing::internal::GetCapturedStderr();
#if defined(TACT_DIAGNOSTICS_OFF)
  EXPECT_TRUE(log.empty());
#else
  EXPECT_NE(log.find("TACT-W1006"), std::string::npos);
  EXPECT_NE(log.find("TACT-W2009"), std::string::npos);
#endif
}
