#include <gtest/gtest.h>

#include "tact/component/application.hpp"
#include "tact/component/module.hpp"

struct Host : tact::Application<>
{};

struct Pub : tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, "N">>
{
  using Module::Module;
  using Out = tact::OutPort<int, "N">;
};

struct Sub : tact::Module<Host, tact::SelfTrigger, tact::InPort<int, "N">>
{
  using Module::Module;
  using In = tact::InPort<int, "N">;
};

TEST(DiagnosticsStats, DistinctVersionsAndSkips)
{
  Host host;
  Pub pub(host);
  Sub sub(host);
  host.init();
  for (int i = 1; i <= 10; ++i) {
    pub.send<"N">(std::move(i));
  }
  (void)sub.get<"N">();
  for (int i = 11; i <= 15; ++i) {
    pub.send<"N">(std::move(i));
  }
  (void)sub.get<"N">();
  (void)sub.get<"N">();
#if TACT_RUNTIME_STATS
  const auto & in = static_cast<const Sub::In &>(sub);
  EXPECT_EQ(in.stats().consume_count.load(), 2u);
  EXPECT_EQ(in.stats().skip_count.load(), 4u);
  const auto & out = static_cast<const Pub::Out &>(pub);
  EXPECT_EQ(out.stats().publish_count.load(), 15u);
#else
  GTEST_SKIP() << "TACT_RUNTIME_STATS off";
#endif
}
