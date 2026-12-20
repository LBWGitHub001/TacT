#ifndef TACT_EXAMPLES_28_AUTO_AIM_APPLICATION_HPP
#define TACT_EXAMPLES_28_AUTO_AIM_APPLICATION_HPP

#include <optional>
#include <utility>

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
using Raw = tact::Topic<"RawFrame">;
using Output = tact::Topic<"AimCommand">;
/// 设备回放先写姿态，后发同一采集时间的图像。
struct Camera : tact::Device<Host, tact::OutPort<Frame, Raw>>
{
  using Device::Device;
  Pose * yaw = nullptr;
  void init() override { CREATE_GLOBAL_BUS(yaw); }
  /// @param frame 图像观测
  /// @param angle 对应姿态，空值模拟传感器丢包
  void replay(Frame frame, std::optional<int> angle)
  {
    if (angle) yaw->put(tact::Timestamp{frame.id}, *angle);
    this->Port::send<Raw>(std::move(frame));
  }
};
struct Detector;
/// 按帧号精确查询姿态，不使用较新的样本替代。
struct Solver : tact::Process<Detector>
{
  using Process::Process;
  Pose::ReadOnly yaw;
  void init() override { CREATE_GLOBAL_BUS(yaw); }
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
struct Detector : tact::Module<Host, tact::SelfTrigger, tact::InPort<Frame, Raw>,
                               tact::OutPort<Command, Output>>
{
  using Module::Module;
  Solver solver{*this};
  Aimer aimer{*this};
  tact::LocalBus<int, tact::Topic<"ProcessedFrame">> * last = nullptr;
  void init() override { CREATE_LOCAL_BUS(last); }
  void run() override
  {
    const Frame * frame = this->Port::get<Raw>();
    if (!frame || frame->id <= last->get_or(-1)) return;
    last->put(frame->id);
    this->Port::send<Output>(aimer.make(frame->id, solver.solve(*frame)));
  }
};

/// 下行端按帧号去重，分别统计正常和降级指令。
struct UartSink : tact::Module<Host, tact::SelfTrigger, tact::InPort<Command, Output>>
{
  using Module::Module;
  Command last{-1, 0, false};
  int accepted = 0;
  int rejected = 0;
  void run() override
  {
    if (const Command * cmd = this->Port::get<Output>(); cmd && cmd->id > last.id) {
      last = *cmd;
      if (cmd->valid) {
        ++accepted;
      } else {
        ++rejected;
      }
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
};

static_assert(tact::check_application<Camera, Detector, UartSink>());
}  // namespace lesson_28_auto_aim

#endif  // TACT_EXAMPLES_28_AUTO_AIM_APPLICATION_HPP
