#ifndef TACT_EXAMPLES_28_AUTO_AIM_APPLICATION_HPP
#define TACT_EXAMPLES_28_AUTO_AIM_APPLICATION_HPP

#include <optional>
#include <utility>
#include <iostream>

#include "tact/tact.hpp"

namespace lesson_28_auto_aim
{
using Host = tact::Application<>;

using Pose = tact::GlobalBus<int, tact::Topic<"GimbalYaw">>;
/// 在消费者运行之前写入安全初值。
struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { this->init_memory<int, tact::Topic<"GimbalYaw">>(8); }
};

/// 帧号贯穿设备、检测和下行指令，缺失的观测不复用上帧。
struct Frame
{
  int id;
  int pixel;
  bool visible;
};
struct Command
{
  int id;
  int correction;
  bool valid;
};
/// 设备回放先写姿态，后发同一采集时间的图像。
struct Camera : tact::Device<Host, tact::OutPort<Frame, "RawFrame">>
{
  using Device::Device;
  Pose * yaw = nullptr;
  void init() override { InitBus(yaw); }
  /// @param frame 图像观测
  /// @param angle 对应姿态，空值模拟传感器丢包
  void replay(Frame frame, std::optional<int> angle)
  {
    if (angle) yaw->put(tact::Timestamp{frame.id}, *angle);
    send<"RawFrame">(std::move(frame));
  }
};
struct Detector;
/// 按帧号精确查询姿态，不使用较新的样本替代。
struct Solver : tact::Process<Detector>
{
  using Process::Process;
  Pose::ReadOnly yaw;
  void init() override { InitBus(yaw); }
  /// @return 模拟偏移，姿态或观测缺失时返回空。
  std::optional<int> solve(const Frame & frame)
  {
    auto sample = yaw.at(tact::Timestamp{frame.id});
    if (!sample || !frame.visible) return std::nullopt;
    return frame.pixel - 320 + *sample->get();
  }
};

/// 缺失时仍输出带原帧号的无效指令。
struct Aimer : tact::Process<Detector>
{
  using Process::Process;
  /// @return 本帧是否允许采用修正量。
  Command make(int id, std::optional<int> offset) const
  {
    return {id, offset.value_or(0), offset.has_value()};
  }
};

/// 同步执行解算与决策，将最后处理的帧号留在本模块内。
struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">,
                               tact::OutPort<Command, "AimCommand">>
{
  using Module::Module;
  Solver solver{*this};
  Aimer aimer{*this};
  tact::LocalRW<int, "ProcessedFrame"> last;
  void init() override { InitBus(last); }
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame || frame->id <= last.get_or(-1)) return;
    last.put(frame->id);
    send<"AimCommand">(aimer.make(frame->id, solver.solve(*frame)));
  }
};

/// 下行端按帧号去重，分别统计正常和降级指令。
struct UartSink : tact::Module<Host, tact::Listen<"AimCommand">, tact::InPort<Command, "AimCommand">>
{
  using Module::Module;
  Command last{-1, 0, false};
  int accepted = 0;
  int rejected = 0;
  int correction = 0;
  int limit = 10;
  bool valid = true;
  void run() override
  {
    if (const Command * cmd = get<"AimCommand">(); cmd && cmd->id > last.id)
    {
      last = *cmd;
      if (cmd->valid)
      {
        correction = cmd->correction;
        valid &= correction == 10 + accepted;
        ++accepted;
      }
      else
      {
        ++rejected;
        if ((cmd->id - 42) % 3 == 2)
        {
          std::cout << "correction=" << correction << " valid=" << accepted
                    << " invalid=" << rejected << std::endl;
          valid &= rejected == 2 * accepted;
          if (cmd->id >= 41 + 3 * limit) this->parent().request_stop();
        }
      }
    }
  }
};

struct Replay : tact::Module<Host, tact::Timer<250>>
{
  Replay(Host & host, Camera & camera) : Module(host), camera(camera) {}

  Camera & camera;
  int tick = 0;
  void run() override
  {
    const int round = tick / 4;
    const int id = 42 + 3 * round;
    switch (tick++ % 4)
    {
    case 0:
      camera.replay({id, 327 + round, true}, 3);
      break;
    case 1:
      camera.replay({id + 1, 327, true}, std::nullopt);
      break;
    case 2:
      camera.replay({id + 2, 327, false}, 5);
      break;
    case 3:
      camera.replay({id + 2, 327, false}, std::nullopt);
      break;
    }
  }
};

/// 组合设备、初始化、同步过程、两级总线与下行指令。
struct Application : Host
{
  Home home{*this};
  Camera camera{*this};
  Detector detector{*this};
  UartSink uart{*this};
  Replay driver{*this, camera};
};

static_assert(tact::check_application<Camera, Detector, UartSink>());
} // namespace lesson_28_auto_aim

#endif // TACT_EXAMPLES_28_AUTO_AIM_APPLICATION_HPP
