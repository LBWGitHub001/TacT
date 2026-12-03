#ifndef AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

#include "bus_util.hpp"
#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/module/module.hpp"
#include "topics.hpp"

namespace full_app
{

/// 串口。自触发，不走 Port：上行写 GlobalMemory，下行读 GlobalMemory。
///
/// - 上行（下位机 → 视觉）：云台姿态、底盘状态带时间戳；裁判 / 模式只留最新值。
///   对齐 io/protocol.hpp 的 GimbalToVision / ChassisToVision / ReferenceToVision。
/// - 下行（视觉 → 下位机）：读 GimbalController 写的最新指令，每个新指令发出一次。
///
/// 下位机用 inject_* 假装发来一帧；run() 当作读串口循环的一圈。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct UartModule : ckyf::Module<App, ckyf::SelfTrigger>
{
  using Base = ckyf::Module<App, ckyf::SelfTrigger>;
  using typename Base::GlobalAccess;

  ckyf::GlobalBus<GimbalPose, GimbalFrame> & gimbal;
  ckyf::GlobalBus<ChassisState, ChassisFrame> & chassis;
  ckyf::GlobalBus<RefereeState, RefereeLatest> & referee;
  ckyf::GlobalBus<Command, LatestCommand> & command;

  std::atomic<int> sent_count{0};
  std::atomic<int> rx_count{0};

  explicit UartModule(App & app)
      : Base(app),
        gimbal(this->GlobalAccess::template CreateGlobalBus<GimbalPose, GimbalFrame>()),
        chassis(this->GlobalAccess::template CreateGlobalBus<ChassisState, ChassisFrame>()),
        referee(this->GlobalAccess::template CreateGlobalBus<RefereeState, RefereeLatest>()),
        command(this->GlobalAccess::template CreateGlobalBus<Command, LatestCommand>())
  {}

  /// 挂上假时钟后，run() 会按时钟提前下发 IMU。须在线程启动前调用。
  void attach_clock(FakeClock & clock) { clock_ = &clock; }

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
  void run()
  {
    std::vector<Frame> batch;
    {
      std::lock_guard<std::mutex> lock(mu_);
      batch.swap(rx_);
    }
    for (const Frame & f : batch) {
      switch (f.kind) {
        case Kind::Gimbal:
          gimbal.put(ckyf::Timestamp{f.t}, ckyf::DataHandle<GimbalPose>(f.gimbal));
          break;
        case Kind::Chassis:
          chassis.put(ckyf::Timestamp{f.t}, ckyf::DataHandle<ChassisState>(f.chassis));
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
        gimbal.put(
          ckyf::Timestamp{next_auto_t_},
          ckyf::DataHandle<GimbalPose>(GimbalPose{0.001 * next_auto_t_, 0.0, 0.0, 25.0}));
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

  mutable std::mutex mu_;
  std::vector<Frame> rx_;
  std::vector<Command> sent_;
  std::uint64_t last_seq_ = 0;
  FakeClock * clock_ = nullptr;
  std::int64_t next_auto_t_ = 1;
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_UART_MODULE_HPP
