#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <typeinfo>

#include "application.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/trigger/impl/task_loop.hpp"
#include "tact/memory/memory.hpp"
#include "gtest/gtest.h"

TEST(MinApp, OneFrameCameraToDetectAndRecord)
{
  min_app::Application app;
  app.init();
  app.CreateGlobalBus<min_app::Transform, tact::Topic<"GimbalPose">>().put(tact::Timestamp{0},
                                                                           min_app::Transform{5});
  app.spin_once();
  EXPECT_EQ(app.recorder.last_id, 0);
  EXPECT_EQ(app.aim.last.count, 5);
  EXPECT_NE(app.detector.fsm->get(), nullptr);
  EXPECT_EQ(app.detector.fsm->get()->n, 1);
}

TEST(MinApp, InfoHasProcessAndDataflow)
{
  min_app::Application app;
  app.init();
  const std::string readable = app.struct_info();
  const std::string symbol = app.struct_symbol();
  EXPECT_NE(readable.find("Application"), std::string::npos);
  EXPECT_NE(readable.find("Module"), std::string::npos);
  EXPECT_NE(readable.find("Process"), std::string::npos);
  EXPECT_NE(readable.find("Dataflow:"), std::string::npos);
  EXPECT_NE(readable.find("RawImage"), std::string::npos);
  EXPECT_NE(readable.find("->"), std::string::npos);
  EXPECT_NE(symbol.find(typeid(tact::Topic<"RawImage">).name()), std::string::npos);
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"name\": \"min_app::CameraModule\""), std::string::npos);
  EXPECT_NE(view.find("\"layer\": \"Process\""), std::string::npos);
  EXPECT_EQ(view.find("YoloDetect"), std::string::npos);
  EXPECT_EQ(readable.find("YoloDetect"), std::string::npos);
  EXPECT_NE(view.find("RawImage"), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"port\""), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"bus\""), std::string::npos);
  EXPECT_NE(view.find("GimbalPose"), std::string::npos);
  EXPECT_NE(view.find("DetectionState"), std::string::npos);
  EXPECT_NE(
    view.find("\"capabilities\": [\"memory.global\", \"bus.global\", \"wire\"]"),
    std::string::npos);
  EXPECT_NE(view.find("\"host\": \"0\""), std::string::npos);
  EXPECT_NE(view.find("\"clients\": [\"0.1\"]"), std::string::npos);
}

TEST(MinApp, ThreadedCameraAndTaskLoops)
{
  min_app::Application app;
  app.init();
  app.CreateGlobalBus<min_app::Transform, tact::Topic<"GimbalPose">>().put(tact::Timestamp{0},
                                                                           min_app::Transform{5});

  tact::TaskLoop<min_app::DetectorModule> det(app.detector);
  tact::TaskLoop<min_app::RecorderModule> rec(app.recorder);
  tact::TaskLoop<min_app::AimModule> aim(app.aim);
  det.start();
  rec.start();
  aim.start();

  std::atomic<bool> cam_stop{false};
  std::thread cam([&] {
    while (!cam_stop.load()) {
      app.camera.run();
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
  });

  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  cam_stop.store(true);
  cam.join();
  det.request_stop();
  rec.request_stop();
  aim.request_stop();
  det.join();
  rec.join();
  aim.join();

  EXPECT_GE(app.recorder.last_id, 0);
  EXPECT_GE(app.aim.last.count, 0);
  EXPECT_NE(app.detector.fsm->get(), nullptr);
  EXPECT_GE(app.detector.fsm->get()->n, 1);
}
