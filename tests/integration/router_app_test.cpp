#include <string>
#include <type_traits>
#include <utility>

#include "application.hpp"
#include "gtest/gtest.h"

TEST(RouterApp, SpinOnceSwitchesMaskAndIndex)
{
  router_app::Application app;
  app.init();
  app.controller.mask.store(~0ull);
  app.controller.index.store(0);
  app.spin_once();
  EXPECT_EQ(app.sink_a.count, 1);
  EXPECT_EQ(app.sink_b.count, 1);
  EXPECT_EQ(app.sink.count, 1);
  EXPECT_EQ(app.sink.last_id, 0);

  app.controller.mask.store(1ull << 1);
  app.controller.index.store(1);
  app.spin_once();
  EXPECT_EQ(app.sink_a.count, 1);
  EXPECT_EQ(app.sink_b.count, 2);
  EXPECT_EQ(app.sink.count, 2);
  EXPECT_EQ(app.sink.last_id, 1);
}

TEST(RouterApp, FanoutAndSelectorAreRoutersWithoutThread)
{
  using Fan = decltype(std::declval<router_app::Application>().fanout);
  using Sel = decltype(std::declval<router_app::Application>().selector);
  static_assert(std::is_same_v<typename Fan::LayerType, tact::layer::Router>, "");
  static_assert(std::is_same_v<typename Sel::LayerType, tact::layer::Router>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, Fan>, "");
  static_assert(std::is_base_of_v<tact::enable_thread, router_app::ControllerModule>, "");

  router_app::Application app;
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"role\": \"DataFanout\""), std::string::npos);
  EXPECT_NE(view.find("\"role\": \"DataSelector\""), std::string::npos);
  EXPECT_NE(view.find("\"layer\": \"Router\""), std::string::npos);
  EXPECT_NE(view.find("\"layer\": \"Module\""), std::string::npos);
}
