#ifndef REFACTOR_EXAMPLES_FANOUT_APP_TRACKER_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_TRACKER_MODULE_HPP

#include <atomic>
#include <vector>

#include "framework/memory/local_bus.hpp"
#include "framework/module/module.hpp"
#include "topics.hpp"

namespace fanout_app
{

struct Application;

/// 跟踪器：状态机放 LocalBus。同一份 TargetFrame 扇出三路：
/// 规划（TrackToPlan）、目标信息（TrackToInfo）、debug（TrackToDebug）。
///
/// 框架不做隐式扇出：一对多就是三个 OutPort、三个 Topic、三次显式 send。按帧号去重。
struct TrackerModule : ckyf::Module<
                         Application,
                         ckyf::InputTrigger,
                         ckyf::InPort<Detection, DetToTrack>,
                         ckyf::OutPort<TargetFrame, TrackToPlan>,
                         ckyf::OutPort<TargetFrame, TrackToInfo>,
                         ckyf::OutPort<TargetFrame, TrackToDebug>>
{
  using Base = ckyf::Module<
    Application,
    ckyf::InputTrigger,
    ckyf::InPort<Detection, DetToTrack>,
    ckyf::OutPort<TargetFrame, TrackToPlan>,
    ckyf::OutPort<TargetFrame, TrackToInfo>,
    ckyf::OutPort<TargetFrame, TrackToDebug>>;

  /// @param parent 装配根
  explicit TrackerModule(Application & parent);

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
  ckyf::LocalBus<TrackFsmState, TrackFsm> & fsm_;
  int last_id_ = -1;
  TargetFrame last_target_{};
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_TRACKER_MODULE_HPP
