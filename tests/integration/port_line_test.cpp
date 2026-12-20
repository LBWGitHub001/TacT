#include <chrono>
#include <string>
#include <thread>
#include <typeinfo>

#include "application.hpp"
#include "gtest/gtest.h"

TEST(PortLine, SpinDeliversConvolvedSamples)
{
  port_line::Application app;
  app.init();
  std::thread spinner([&] { app.spin(); });
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
  while (app.convolve.count < 1 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  app.request_stop();
  spinner.join();
  EXPECT_GE(app.convolve.count, 1);
}

TEST(PortLine, InfoHasLinearDataflow)
{
  port_line::Application app;
  const std::string readable = app.struct_info();
  const std::string symbol = app.struct_symbol();
  EXPECT_NE(readable.find("Dataflow:"), std::string::npos);
  EXPECT_NE(readable.find("->"), std::string::npos);
  EXPECT_NE(readable.find("port_line::GenerateModule"), std::string::npos);
  EXPECT_NE(readable.find("SineSample"), std::string::npos);
  EXPECT_EQ(readable.find(typeid(tact::Topic<"SineSample">).name()), std::string::npos);
  EXPECT_NE(symbol.find(typeid(port_line::GenerateModule).name()), std::string::npos);
  EXPECT_NE(symbol.find(typeid(tact::Topic<"SineSample">).name()), std::string::npos);

  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"name\": \"port_line::GenerateModule\""), std::string::npos);
  EXPECT_NE(view.find("\"id\": \"0.0\""), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"port\""), std::string::npos);
  EXPECT_NE(view.find("\"from\": \"0.0\""), std::string::npos);
  EXPECT_NE(view.find("\"to\": \"0.1\""), std::string::npos);
  EXPECT_NE(
    view.find(
      "\"capabilities\": [\"port\", \"trigger\", \"thread\", \"memory.local\", "
      "\"bus.global\", \"bus.local\"]"),
    std::string::npos);
  EXPECT_EQ(view.find("\"kind\": \"bus\""), std::string::npos);
}
