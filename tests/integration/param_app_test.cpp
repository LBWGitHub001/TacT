#include <chrono>
#include <string>
#include <thread>
#include <vector>

#include "application.hpp"
#include "gtest/gtest.h"

#ifndef PARAM_APP_YAML
#error "PARAM_APP_YAML 由 tests/CMakeLists.txt 传入"
#endif

namespace
{

using param_app::Application;

TEST(ParamApp, BuiltinConfigBindsReadOnly)
{
  Application app;
  app.init();
  const auto & src = app.source.parameter_.value();
  EXPECT_DOUBLE_EQ(src.amplitude, 1.0);
  EXPECT_DOUBLE_EQ(src.hertz, 5.0);
  EXPECT_DOUBLE_EQ(src.offset, 0.0);
  EXPECT_DOUBLE_EQ(app.filter.parameter_.value().r_yaw, 0.5);
  EXPECT_DOUBLE_EQ(app.sink.ekf_.value().radius, 0.2765);
  EXPECT_EQ(app.sink.ekf_.value().ids, (std::vector<int>{1, 2, 3}));
  EXPECT_EQ(app.sink.app_.value().retry, 3);
  EXPECT_TRUE(app.sink.app_.value().enabled);
  EXPECT_EQ(app.sink.app_.value().name, "param_app");
}

TEST(ParamApp, FileConfigBindsSameKeys)
{
  Application app(PARAM_APP_YAML);
  app.init();
  EXPECT_DOUBLE_EQ(app.source.parameter_.value().amplitude, 1.0);
  EXPECT_DOUBLE_EQ(app.filter.parameter_.value().r_yaw, 0.5);
  EXPECT_EQ(app.sink.app_.value().name, "param_app");
}

TEST(ParamApp, ReadersShareOneObject)
{
  Application app;
  app.init();
  using Bus = tact::GlobalBus<param_app::SourceParams, param_app::SourceCfg>;
  Bus::ReadOnly other(app.CreateGlobalBus<param_app::SourceParams, param_app::SourceCfg>());
  EXPECT_EQ(&app.source.parameter_.value(), &other.value());
  EXPECT_EQ(&app.filter.parameter_.value(), &app.sink.ekf_.value());
}

TEST(ParamApp, SpinOnceUsesCachedParams)
{
  Application app;
  app.init();
  for (int i = 0; i < 5; ++i) {
    app.spin_once();
  }
  EXPECT_EQ(app.source.n, 5);
  EXPECT_EQ(app.filter.runs, 5);
  EXPECT_EQ(app.sink.count, 5);
  EXPECT_NE(app.sink.last, app.source.parameter_.value().offset);
}

TEST(ParamApp, ThreadedSpinProducesFrames)
{
  Application app;
  app.init();
  std::thread spinner([&] { app.spin(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
  while (app.sink.count < 1 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  app.request_stop();
  spinner.join();
  EXPECT_GE(app.sink.count, 1);
}

TEST(ParamApp, StructViewHasPortChain)
{
  Application app;
  app.init();
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"name\": \"param_app::SourceModule\""), std::string::npos);
  EXPECT_NE(view.find("\"name\": \"param_app::FilterModule\""), std::string::npos);
  EXPECT_NE(view.find("\"name\": \"param_app::SinkModule\""), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"port\""), std::string::npos);
  EXPECT_NE(view.find("\"layer\": \"Initial\""), std::string::npos);
  EXPECT_NE(view.find("\"name\": \"param_app::Server\""), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"bus\""), std::string::npos);
  EXPECT_NE(view.find("\"topic\": \"param_app::SourceCfg\""), std::string::npos);
}

}  // namespace
