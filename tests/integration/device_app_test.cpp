#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <type_traits>

#include "application.hpp"
#include "gtest/gtest.h"

namespace
{

bool wait_for(const std::function<bool()> & cond, std::chrono::milliseconds timeout)
{
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  while (std::chrono::steady_clock::now() < deadline) {
    if (cond()) {
      return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return cond();
}

}  // namespace

TEST(DeviceApp, SelfHeldThreadFeedsInputTrigger)
{
  static_assert(
    std::is_same_v<typename device_app::CameraDevice::LayerType, tact::layer::Device>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, device_app::CameraDevice>, "");
  static_assert(std::is_base_of_v<tact::enable_thread, device_app::SinkModule>, "");

  device_app::Application app;
  app.init();
  std::thread spinner([&] { app.spin(); });
  ASSERT_TRUE(wait_for([&] { return app.sink.count.load() >= 1; }, std::chrono::milliseconds(500)));
  app.request_stop();
  spinner.join();
  EXPECT_GE(app.sink.count.load(), 1);
}

TEST(DeviceApp, ViewLayerIsDeviceWithoutThreadCapability)
{
  device_app::Application app;
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Device\""), std::string::npos);
  EXPECT_NE(view.find("\"layer\": \"Module\""), std::string::npos);
  EXPECT_NE(
    view.find("\"capabilities\": [\"port\", \"memory.local\", \"bus.global\", \"bus.local\"]"),
    std::string::npos);
  EXPECT_NE(view.find("\"trigger\": \"InputTrigger\""), std::string::npos);
}
