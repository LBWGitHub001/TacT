#include <gtest/gtest.h>

#include "tact/component/application.hpp"
#include "tact/component/module.hpp"
#include "tact/core/check/check_application.hpp"
#include "tact/core/diag/catalog.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/diag/runtime_stats.hpp"
#include "tact/memory/memory.hpp"

TEST(Diagnostics, CatalogHasSixtyEightEntries)
{
  EXPECT_EQ(tact::diag::kCatalogSize, 68u);
  EXPECT_NE(tact::diag::find("TACT-E1005"), nullptr);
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
