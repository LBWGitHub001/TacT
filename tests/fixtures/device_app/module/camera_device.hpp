#ifndef TACT_EXAMPLES_DEVICE_APP_CAMERA_DEVICE_HPP
#define TACT_EXAMPLES_DEVICE_APP_CAMERA_DEVICE_HPP

#include <chrono>
#include <mutex>
#include <thread>

#include "tact/tact.hpp"
#include "types.hpp"

namespace device_app
{

struct Application;

/// SDK 风格相机：自持线程里 send，框架不开线程。
struct CameraDevice : tact::Device<Application, tact::OutPort<Frame, tact::Topic<"RawImage">>>
{
  using Base = tact::Device<Application, tact::OutPort<Frame, tact::Topic<"RawImage">>>;

  explicit CameraDevice(Application & parent) : Base(parent) {}

  CameraDevice(const CameraDevice &) = delete;
  CameraDevice & operator=(const CameraDevice &) = delete;

  ~CameraDevice() { request_stop(); }

  void init() override { worker_ = std::thread([this] { loop(); }); }

  void request_stop() override
  {
    tact::IPlugin::request_stop();
    std::lock_guard<std::mutex> lock(join_mu_);
    if (worker_.joinable()) {
      worker_.join();
    }
  }

 private:
  void loop()
  {
    int id = 0;
    while (!stopping()) {
      this->Port::template send<tact::Topic<"RawImage">>(Frame{id});
      ++id;
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
  }

  std::mutex join_mu_;
  std::thread worker_;
};

}  // namespace device_app

#endif  // TACT_EXAMPLES_DEVICE_APP_CAMERA_DEVICE_HPP
