#ifndef AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "topics.hpp"

namespace full_app
{

struct Application;

/// 串口。Device：无 Port，用 GlobalBus 上下行。框架不开线程。
///
/// - 上行：云台 / 底盘带时间戳；裁判只留最新值。
/// - 下行：读 Tracker 写出的最新指令，每个新 seq 发出一次。
///
/// 同步测试直接 `run()`；实跑 `start()`。inject_* 假装下位机来帧。
struct Uart : tact::Device<Application>
{
  using Base = tact::Device<Application>;
  using typename Base::GlobalAccess;

  tact::GlobalBus<GimbalPose, GimbalFrame> * gimbal = nullptr;
  tact::GlobalBus<ChassisState, ChassisFrame> * chassis = nullptr;
  tact::GlobalBus<RefereeState, RefereeLatest> * referee = nullptr;
  tact::GlobalBus<Command, LatestCommand> * command = nullptr;

  std::atomic<int> sent_count{0};
  std::atomic<int> rx_count{0};

  explicit Uart(Application & app) : Base(app) {}

  Uart(const Uart &) = delete;
  Uart & operator=(const Uart &) = delete;

  ~Uart() { request_stop(); }

  void init() override
  {
    gimbal = &this->GlobalAccess::template CreateGlobalBus<GimbalPose, GimbalFrame>();
    chassis = &this->GlobalAccess::template CreateGlobalBus<ChassisState, ChassisFrame>();
    referee = &this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>();
    command = &this->GlobalAccess::template CreateGlobalBus<Command, LatestCommand>();
  }

  /// 挂上假时钟后，run() 会按时钟提前下发 IMU。须在 `start()` 前调用。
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

  /// 下位机发来云台姿态（0x14）。
  void inject_gimbal(std::int64_t t, const GimbalPose & pose)
  {
    Frame f{};
    f.kind = Kind::Gimbal;
    f.t = t;
    f.gimbal = pose;
    push(f);
  }

  /// 下位机发来底盘状态（0x86）。
  void inject_chassis(std::int64_t t, const ChassisState & state)
  {
    Frame f{};
    f.kind = Kind::Chassis;
    f.t = t;
    f.chassis = state;
    push(f);
  }

  /// 下位机发来裁判 / 操作手模式（0x2F）。
  void inject_mode(Mode mode, int right_down = 0)
  {
    Frame f{};
    f.kind = Kind::Referee;
    f.referee = RefereeState{mode, right_down};
    push(f);
  }

  /// 读串口循环的一圈：收下位机帧写入 GlobalMemory，再把新指令发出去。
  void run() override
  {
    this->ensure_inited();
    poll();
  }

  void request_stop() override
  {
    tact::IPlugin::request_stop();
    std::lock_guard<std::mutex> lock(join_mu_);
    if (worker_.joinable()) {
      worker_.join();
    }
  }

  /// @return 已发出的指令序列副本
  std::vector<Command> sent_log() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return sent_;
  }

  /// @return 最后一条已发出的指令；没发过则 source 为 None
  Command last_sent() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return sent_.empty() ? Command{} : sent_.back();
  }

 private:
  enum class Kind { Gimbal, Chassis, Referee };

  struct Frame
  {
    Kind kind = Kind::Gimbal;
    std::int64_t t = 0;
    GimbalPose gimbal{};
    ChassisState chassis{};
    RefereeState referee{};
  };

  void push(const Frame & f)
  {
    std::lock_guard<std::mutex> lock(mu_);
    rx_.push_back(f);
  }

  void poll()
  {
    std::vector<Frame> batch;
    {
      std::lock_guard<std::mutex> lock(mu_);
      batch.swap(rx_);
    }
    for (const Frame & f : batch) {
      switch (f.kind) {
        case Kind::Gimbal:
          gimbal->put(tact::Timestamp{f.t}, f.gimbal);
          break;
        case Kind::Chassis:
          chassis->put(tact::Timestamp{f.t}, f.chassis);
          break;
        case Kind::Referee:
          put_latest(referee, f.referee);
          break;
      }
      rx_count.fetch_add(1);
    }

    if (clock_ != nullptr) {
      const std::int64_t ahead = clock_->now.load() + 2;
      while (next_auto_t_ <= ahead) {
        gimbal->put(
          tact::Timestamp{next_auto_t_}, GimbalPose{0.001 * next_auto_t_, 0.0, 0.0, 25.0});
        ++next_auto_t_;
      }
    }

    const auto cmd = get_latest(command);
    if (cmd.has_value() && cmd->seq != last_seq_) {
      last_seq_ = cmd->seq;
      std::lock_guard<std::mutex> lock(mu_);
      sent_.push_back(*cmd);
      sent_count.fetch_add(1);
    }
  }

  void loop()
  {
    while (!stopping()) {
      poll();
      std::this_thread::sleep_for(std::chrono::microseconds(200));
    }
  }

  mutable std::mutex mu_;
  std::mutex join_mu_;
  std::thread worker_;
  std::vector<Frame> rx_;
  std::vector<Command> sent_;
  std::uint64_t last_seq_ = 0;
  FakeClock * clock_ = nullptr;
  std::int64_t next_auto_t_ = 1;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP
