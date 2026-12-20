#ifndef AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

#include "bus_util.hpp"
#include "tact/tact.hpp"
#include "types.hpp"

namespace full_app
{

/// 串口。Module：`InputTrigger<tact::Topic<"SelectedCommand">>`
/// 听指令门铃；同一拍里收上行、发下行。
///
/// 收发一体，只有这一条框架线程碰「库」（这里是假队列）。不要再起自持线程。
///
/// - 上行：云台 / 底盘带时间戳；裁判只留最新值。
/// - 下行：门铃响后 `get<tact::Topic<"SelectedCommand">>()`，每个新 seq 发出一次。
///
/// 同步测试直接 `run()`（先收 IMU 再出帧）。实跑靠 `app.spin()`。inject_* 假装下位机来帧。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct Uart : tact::Module<App, tact::InputTrigger<tact::Topic<"SelectedCommand">>,
                           tact::InPort<Command, tact::Topic<"SelectedCommand">>>
{
  using Base = tact::Module<App, tact::InputTrigger<tact::Topic<"SelectedCommand">>,
                            tact::InPort<Command, tact::Topic<"SelectedCommand">>>;
  using typename Base::Port;
  using typename Base::GlobalAccess;

  tact::GlobalBus<GimbalPose, tact::Topic<"GimbalPose">> * gimbal = nullptr;
  tact::GlobalBus<ChassisState, tact::Topic<"ChassisState">> * chassis = nullptr;
  tact::GlobalBus<RefereeState, tact::Topic<"RefereeState">> * referee = nullptr;

  std::atomic<int> sent_count{0};
  std::atomic<int> rx_count{0};

  explicit Uart(App & app) : Base(app) {}

  Uart(const Uart &) = delete;
  Uart & operator=(const Uart &) = delete;

  void init() override
  {
    CREATE_GLOBAL_BUS(gimbal);
    CREATE_GLOBAL_BUS(chassis);
    CREATE_GLOBAL_BUS(referee);
  }

  /// 挂上假时钟后，run() 会按时钟提前下发 IMU。须在 `spin()` 前调用。
  void attach_clock(FakeClock & clock) { clock_ = &clock; }

  /// 下位机发来云台姿态（0x14）。下一拍 `run()` 写入 GlobalBus。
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
  ///
  /// 总线已绑定时立刻写入，CameraSwitch 不必等指令门铃才看到切模式。
  void inject_mode(Mode mode, int right_down = 0)
  {
    RefereeState state{mode, right_down};
    if (referee != nullptr) {
      put_latest(referee, state);
      rx_count.fetch_add(1);
      return;
    }
    Frame f{};
    f.kind = Kind::Referee;
    f.referee = state;
    push(f);
  }

  /// 一拍：收下位机帧写入 GlobalMemory，再把新指令发出去。
  void run() override { poll(); }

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

    const Command * cmd = this->Port::template get<tact::Topic<"SelectedCommand">>();
    if (cmd != nullptr && cmd->seq != last_seq_) {
      last_seq_ = cmd->seq;
      std::lock_guard<std::mutex> lock(mu_);
      sent_.push_back(*cmd);
      sent_count.fetch_add(1);
    }
  }

  mutable std::mutex mu_;
  std::vector<Frame> rx_;
  std::vector<Command> sent_;
  std::uint64_t last_seq_ = 0;
  FakeClock * clock_ = nullptr;
  std::int64_t next_auto_t_ = 1;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP
