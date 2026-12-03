#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <typeinfo>

#include "application.hpp"
#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/trigger/task_loop.hpp"
#include "gtest/gtest.h"

TEST(MinApp, OneFrameCameraToDetectAndRecord)
{
  min_app::Application app;
  app.CreateGlobalBus<min_app::Transform, min_app::GimbalFrame>().put(
    refactor::Timestamp{0}, refactor::DataHandle<min_app::Transform>(min_app::Transform{5}));
  app.spin_once();
  EXPECT_EQ(app.recorder.last_id, 0);
  EXPECT_EQ(app.aim.last.count, 5);
  EXPECT_NE(app.detector.fsm.get(), nullptr);
  EXPECT_EQ(app.detector.fsm.get()->n, 1);
}

TEST(MinApp, InfoHasStageAndDataflow)
{
  min_app::Application app;
  const std::string text = app.info();
  EXPECT_NE(text.find("Application"), std::string::npos);
  EXPECT_NE(text.find("Module"), std::string::npos);
  EXPECT_NE(text.find("Stage"), std::string::npos);
  EXPECT_NE(text.find("Dataflow:"), std::string::npos);
  EXPECT_NE(text.find(typeid(min_app::CamToDet).name()), std::string::npos);
  EXPECT_NE(text.find("->"), std::string::npos);
}

TEST(MinApp, ThreadedCameraAndTaskLoops)
{
  min_app::Application app;
  app.CreateGlobalBus<min_app::Transform, min_app::GimbalFrame>().put(
    refactor::Timestamp{0}, refactor::DataHandle<min_app::Transform>(min_app::Transform{5}));

  refactor::TaskLoop<min_app::DetectorModule<min_app::Application>> det(app.detector);
  refactor::TaskLoop<min_app::RecorderModule<min_app::Application>> rec(app.recorder);
  refactor::TaskLoop<min_app::AimModule<min_app::Application>> aim(app.aim);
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
  EXPECT_NE(app.detector.fsm.get(), nullptr);
  EXPECT_GE(app.detector.fsm.get()->n, 1);
}
