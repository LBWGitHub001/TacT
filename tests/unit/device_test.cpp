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
  EXPECT_NE(
    view.find("\"capabilities\": [\"port\", \"memory.local\", \"bus.global\", \"bus.local\"]"),
    std::string::npos);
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

struct Pose
{};

struct Gimbal
{};

struct Fsm
{};

struct CamDevWithBus : tact::Device<Host, tact::OutPort<Frame, Cam>>
{
  using Base = tact::Device<Host, tact::OutPort<Frame, Cam>>;
  using typename Base::GlobalAccess;
  using typename Base::LocalAccess;

  explicit CamDevWithBus(Host & host) : Base(host) {}

  tact::GlobalBus<Pose, Gimbal> * gimbal = nullptr;
  tact::LocalBus<int, Fsm> * fsm = nullptr;

  void init() override
  {
    gimbal = &this->GlobalAccess::template CreateGlobalBus<Pose, Gimbal>();
    fsm = &this->LocalAccess::template CreateLocalBus<int, Fsm>();
  }
};

TEST(Device, CreateGlobalAndLocalBus)
{
  Host app;
  CamDevWithBus cam(app);
  app.init();
  ASSERT_NE(cam.gimbal, nullptr);
  ASSERT_NE(cam.fsm, nullptr);
  cam.gimbal->put(tact::Timestamp{1}, Pose{});
  cam.fsm->put(7);
  EXPECT_TRUE(cam.gimbal->at(tact::Timestamp{1}).has_value());
  EXPECT_EQ(*cam.fsm->get(), 7);

  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"kind\": \"bus\""), std::string::npos);
  EXPECT_NE(view.find("Gimbal"), std::string::npos);
  EXPECT_NE(view.find("\"scope\": \"local\""), std::string::npos);
}

struct BusOnlyDev : tact::Device<Host>
{
  using Base = tact::Device<Host>;
  using typename Base::GlobalAccess;

  explicit BusOnlyDev(Host & host) : Base(host) {}

  tact::GlobalBus<Pose, Gimbal> * gimbal = nullptr;

  void init() override
  {
    gimbal = &this->GlobalAccess::template CreateGlobalBus<Pose, Gimbal>();
  }
};

TEST(Device, NoPortStillHasBus)
{
  static_assert(std::is_same_v<typename BusOnlyDev::LayerType, tact::layer::Device>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, BusOnlyDev>, "");

  Host app;
  BusOnlyDev uart(app);
  app.init();
  ASSERT_NE(uart.gimbal, nullptr);
  uart.gimbal->put(tact::Timestamp{1}, Pose{});
  EXPECT_TRUE(uart.gimbal->at(tact::Timestamp{1}).has_value());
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
