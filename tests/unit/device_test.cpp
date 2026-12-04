#include <chrono>
#include <string>
#include <thread>
#include <type_traits>

#include "tact/tact.hpp"
#include "gtest/gtest.h"

namespace
{

struct Cam
{};

struct Frame
{
  int id = 0;
};

struct Host : tact::Application<>
{};

struct CamDev : tact::Device<Host, tact::OutPort<Frame, Cam>>
{
  using Device::Device;
  int runs = 0;

  void emit(int id) { this->Port::template send<Cam>(Frame{id}); }

  void run() override { ++runs; }
};

struct Sink : tact::Module<Host, tact::InputTrigger<Cam>, tact::InPort<Frame, Cam>>
{
  using Module::Module;
  int last = -1;
  int count = 0;

  void run() override
  {
    const Frame * frame = this->Port::template get<Cam>();
    if (frame == nullptr || frame->id == last) {
      return;
    }
    last = frame->id;
    ++count;
  }
};

TEST(Device, LayerHasPortWithoutTriggerOrThread)
{
  static_assert(std::is_same_v<typename CamDev::LayerType, tact::layer::Device>, "");
  static_assert(std::is_base_of_v<tact::enable_port<tact::OutPort<Frame, Cam>>, CamDev>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, CamDev>, "");
  static_assert(!std::is_base_of_v<tact::thread_capability, CamDev>, "");
  static_assert(!std::is_base_of_v<tact::trigger_capability, CamDev>, "");
  static_assert(tact::check_application<CamDev, Sink>(), "");

  Host app;
  CamDev cam(app);
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Device\""), std::string::npos);
  EXPECT_NE(view.find("\"capabilities\": [\"port\"]"), std::string::npos);
  EXPECT_EQ(view.find("\"thread\""), std::string::npos);
}

TEST(Device, EmitThenDownstreamRunGetsFrame)
{
  Host app;
  CamDev cam(app);
  Sink sink(app);
  cam.emit(3);
  sink.run();
  EXPECT_EQ(sink.count, 1);
  EXPECT_EQ(sink.last, 3);
}

TEST(Device, SpinDoesNotCallRun)
{
  Host app;
  CamDev cam(app);
  app.init();
  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(30));
  EXPECT_EQ(cam.runs, 0);
  app.request_stop();
  spinner.join();
  EXPECT_EQ(cam.runs, 0);
}

}  // namespace
