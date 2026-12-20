#ifndef REFACTOR_EXAMPLES_FANOUT_APP_DEBUG_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_DEBUG_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "types.hpp"

namespace fanout_app
{

struct Application;

/// debug 绘图（对应 omniscope::plot / plot_image 重投影）。用目标的帧号从 GlobalBus
/// 取回原图。这一路最慢：`cost_ms` 模拟每帧绘图耗时。
///
/// 慢不会拖累主链：Tracker 的 tact::Topic<"TrackToDebug"> 槽只留最新一份，来不及处理的帧被覆盖，
/// 所以本模块看到的 frame_id 会跳号，`skipped` 记下漏掉的帧数。
struct DebugPlotModule : tact::Module<
                           Application,
                           tact::InputTrigger<tact::Topic<"TrackToDebug">>,
                           tact::InPort<TargetFrame, tact::Topic<"TrackToDebug">>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<tact::Topic<"TrackToDebug">>, tact::InPort<TargetFrame, tact::Topic<"TrackToDebug">>>;

  /// @param parent 装配根
  explicit DebugPlotModule(Application & parent);

  void init() override;

  /// 每帧模拟绘图耗时（毫秒）。
  std::atomic<int> cost_ms{0};

  std::atomic<int> plotted{0};
  std::atomic<int> image_hits{0};
  std::atomic<int> image_misses{0};
  /// 因覆盖而漏掉的帧数总和。
  std::atomic<int> skipped{0};
  std::atomic<int> last_frame{-1};
  std::atomic<int> last_state{static_cast<int>(TrackState::Lost)};
  FrameLog frame_ids;

  void run() override;

 private:
  tact::GlobalBus<ImageFrame, tact::Topic<"ImageByTime">> * images_ = nullptr;
  int last_id_ = -1;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_DEBUG_MODULE_HPP
