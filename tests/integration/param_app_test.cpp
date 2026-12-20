#include <chrono>
#include <string>
#include <thread>
#include <variant>
#include <vector>

#include "application.hpp"
#include "gtest/gtest.h"

#ifndef PARAM_APP_YAML
#error "PARAM_APP_YAML 由 tests/CMakeLists.txt 传入"
#endif

namespace
{

using param_app::Application;
using ParamBus = tact::GlobalBus<tact::ParamTable, tact::ParamTopic>;

TEST(ParamApp, BuiltinConfigBindsReadOnly)
{
  Application app;
  app.init();
  const tact::ParamTable & params = app.source.parameter_.value();
  EXPECT_DOUBLE_EQ(std::get<double>(params.get("source.amplitude")), 1.0);
  EXPECT_DOUBLE_EQ(std::get<double>(params.get("source.hertz")), 5.0);
  EXPECT_DOUBLE_EQ(std::get<double>(params.get("source.offset")), 0.0);
  EXPECT_DOUBLE_EQ(std::get<double>(app.filter.parameter_.value().get("ekf.r_yaw")), 0.5);
  EXPECT_DOUBLE_EQ(std::get<double>(app.sink.parameter_.value().get("ekf.outpost.radius")), 0.2765);
  EXPECT_EQ(
    std::get<std::vector<double>>(app.sink.parameter_.value().get("ekf.outpost.ids")),
    (std::vector<double>{1, 2, 3}));
  EXPECT_EQ(std::get<int>(app.sink.parameter_.value().get("retry")), 3);
  EXPECT_TRUE(std::get<bool>(app.sink.parameter_.value().get("enabled")));
  EXPECT_EQ(std::get<std::string>(app.sink.parameter_.value().get("name")), "param_app");
}

TEST(ParamApp, FileConfigBindsSameKeys)
{
  Application app(PARAM_APP_YAML);
  app.init();
  EXPECT_DOUBLE_EQ(std::get<double>(app.source.parameter_.value().get("source.amplitude")), 1.0);
  EXPECT_DOUBLE_EQ(std::get<double>(app.filter.parameter_.value().get("ekf.r_yaw")), 0.5);
  EXPECT_EQ(std::get<std::string>(app.sink.parameter_.value().get("name")), "param_app");
}

TEST(ParamApp, ReadersShareOneObject)
{
  Application app;
  app.init();
  ParamBus::ReadOnly other(app.CreateGlobalBus<tact::ParamTable, tact::ParamTopic>());
  EXPECT_EQ(&app.source.parameter_.value(), &other.value());
  EXPECT_EQ(&app.filter.parameter_.value(), &app.sink.parameter_.value());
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
  EXPECT_NE(app.sink.last, std::get<double>(app.source.parameter_.value().get("source.offset")));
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
  EXPECT_NE(view.find("\"layer\": \"Module\""), std::string::npos);
  EXPECT_NE(view.find("Parameter"), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"bus\""), std::string::npos);
  EXPECT_NE(view.find("\"topic\": \"tact::ParamTopic\""), std::string::npos);
}

}  // namespace
