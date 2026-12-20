#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_HIK_CAMERA_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_HIK_CAMERA_HPP

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

#include "tact/tact.hpp"
#include "types.hpp"

namespace full_app_str
{

/// 主相机。Device：自持线程里 send，框架不开线程。
///
/// 同步测试调 `run()` 出一帧（spin_once 仍空）。实跑在 `init()` 之后 `start()`。
/// 没挂时钟时，帧时间戳 = 帧号。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct HikCamera : tact::Device<App, tact::OutPort<ImageFrame, tact::Topic<"HikToSwitch">>>
{
  using Base = tact::Device<App, tact::OutPort<ImageFrame, tact::Topic<"HikToSwitch">>>;
  using typename Base::Port;

  std::atomic<int> next_id{0};
  std::atomic<int> scene_armors{0};
  std::atomic<bool> scene_rune{false};
  std::atomic<double> scene_yaw{0.2};
  std::atomic<double> scene_pitch{0.1};

  explicit HikCamera(App & parent) : Base(parent) {}

  HikCamera(const HikCamera &) = delete;
  HikCamera & operator=(const HikCamera &) = delete;

  ~HikCamera() { request_stop(); }

  /// 挂上假时钟后，帧时间戳取时钟。须在 `start()` 前调用。
  void attach_clock(FakeClock & clock) { clock_ = &clock; }

  /// 起自持线程。同步测试不要调。
  void start()
  {
    std::lock_guard<std::mutex> lock(join_mu_);
    if (worker_.joinable()) {
      return;
    }
    worker_ = std::thread([this] { loop(); });
  }

  /// 一拍出帧。给 SyncPump / 测例用；不经 spin_once。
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
    frame.t = clock_ != nullptr ? clock_->now.fetch_add(1) + 1 : frame.id;
    frame.source = -1;
    frame.scene_armors = scene_armors.load();
    frame.scene_rune = scene_rune.load();
    frame.scene_yaw = scene_yaw.load();
    frame.scene_pitch = scene_pitch.load();
    this->Port::template send<tact::Topic<"HikToSwitch">>(std::move(frame));
  }

  void loop()
  {
    while (!this->stopping()) {
      emit();
      std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
  }

  FakeClock * clock_ = nullptr;
  std::mutex join_mu_;
  std::thread worker_;
};

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_HIK_CAMERA_HPP
