#include <chrono>
#include <string>
#include <thread>

#include "application.hpp"
#include "gtest/gtest.h"

TEST(PortLine, SpinDeliversConvolvedSamples)
{
  port_line::Application app;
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
  const std::string text = app.info();
  EXPECT_NE(text.find("Dataflow:"), std::string::npos);
  EXPECT_NE(text.find("->"), std::string::npos);
}
