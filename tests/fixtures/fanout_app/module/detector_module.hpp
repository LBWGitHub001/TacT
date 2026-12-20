#ifndef REFACTOR_EXAMPLES_FANOUT_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_DETECTOR_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "types.hpp"

namespace fanout_app
{

struct Application;

/// 假检测：按场景描述直接给出装甲板，不跑模型。按帧号去重，重复 run 不重发。
struct DetectorModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                                     tact::InPort<ImageFrame, tact::Topic<"RawImage">>,
                                     tact::OutPort<Detection, tact::Topic<"ArmorObservations">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                            tact::InPort<ImageFrame, tact::Topic<"RawImage">>,
                            tact::OutPort<Detection, tact::Topic<"ArmorObservations">>>;

  /// @param parent 装配根
  explicit DetectorModule(Application & parent);

  std::atomic<int> runs{0};

  void run() override;

 private:
  int last_id_ = -1;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_DETECTOR_MODULE_HPP
