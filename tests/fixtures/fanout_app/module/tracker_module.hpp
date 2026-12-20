#ifndef REFACTOR_EXAMPLES_FANOUT_APP_TRACKER_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_TRACKER_MODULE_HPP

#include <atomic>
#include <vector>

#include "tact/tact.hpp"
#include "types.hpp"

namespace fanout_app
{

struct Application;

/// 跟踪器：状态机放 LocalBus。同一份 TargetFrame 扇出三路：
/// 规划（tact::Topic<"TrackedTarget">）、目标信息（tact::Topic<"TelemetryTarget">）、debug（tact::Topic<"DebugTarget">）。
///
/// 框架不做隐式扇出：一对多就是三个 OutPort、三个 Topic、三次显式 send。按帧号去重。
struct TrackerModule
    : tact::Module<Application, tact::InputTrigger<tact::Topic<"ArmorObservations">>,
                   tact::InPort<Detection, tact::Topic<"ArmorObservations">>,
                   tact::OutPort<TargetFrame, tact::Topic<"TrackedTarget">>,
                   tact::OutPort<TargetFrame, tact::Topic<"TelemetryTarget">>,
                   tact::OutPort<TargetFrame, tact::Topic<"DebugTarget">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"ArmorObservations">>,
                            tact::InPort<Detection, tact::Topic<"ArmorObservations">>,
                            tact::OutPort<TargetFrame, tact::Topic<"TrackedTarget">>,
                            tact::OutPort<TargetFrame, tact::Topic<"TelemetryTarget">>,
                            tact::OutPort<TargetFrame, tact::Topic<"DebugTarget">>>;

  /// @param parent 装配根
  explicit TrackerModule(Application & parent);

  void init() override;

  /// 一步状态机。
  /// @param s 上一拍状态
  /// @param has_armor 本帧是否检测到装甲板
  /// @return 下一拍状态
  static TrackFsmState step(TrackFsmState s, bool has_armor);

  /// @return 当前状态；尚未 run 过为 Lost
  TrackState state() const;

  std::atomic<int> runs{0};
  /// 已向三路扇出的帧号序列。
  FrameLog sent_ids;

  void run() override;

 private:
  tact::LocalBus<TrackFsmState, tact::Topic<"TrackerState">> * fsm_ = nullptr;
  int last_id_ = -1;
  TargetFrame last_target_{};
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_TRACKER_MODULE_HPP
