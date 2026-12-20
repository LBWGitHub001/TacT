#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_USB_CAMERA_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_USB_CAMERA_HPP

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

#include "tact/tact.hpp"
#include "types.hpp"

namespace full_app_str
{

/// 侧视 USB 相机。Device：一路一个 Topic。同步测试 `run()` 出一帧，实跑 `start()`。
///
/// @tparam App 上层 App 层组件
/// @tparam OutTopic 本路输出 Topic
/// @tparam Source 相机编号（0 / 1）
template <typename App, typename OutTopic, int Source>
struct UsbCamera : tact::Device<App, tact::OutPort<ImageFrame, OutTopic>>
{
  using Base = tact::Device<App, tact::OutPort<ImageFrame, OutTopic>>;
  using typename Base::Port;

  std::atomic<int> next_id{0};
  std::atomic<int> scene_armors{0};

  explicit UsbCamera(App & parent) : Base(parent) {}

  UsbCamera(const UsbCamera &) = delete;
  UsbCamera & operator=(const UsbCamera &) = delete;

  ~UsbCamera() { request_stop(); }

  void start()
  {
    std::lock_guard<std::mutex> lock(join_mu_);
    if (worker_.joinable()) {
      return;
    }
    worker_ = std::thread([this] { loop(); });
  }

  void run() override
  {
    this->ensure_inited();
    emit();
  }

  void request_stop() override
  {
    tact::IPlugin::request_stop();
    std::lock_guard<std::mutex> lock(join_mu_);
    if (worker_.joinable()) {
      worker_.join();
    }
  }

 private:
  void emit()
  {
    ImageFrame frame{};
    frame.id = next_id.fetch_add(1);
    frame.t = frame.id;
    frame.source = Source;
    frame.scene_armors = scene_armors.load();
    this->Port::template send<OutTopic>(std::move(frame));
  }

  void loop()
  {
    while (!this->stopping()) {
      emit();
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
  }

  std::mutex join_mu_;
  std::thread worker_;
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_USB_CAMERA_HPP
