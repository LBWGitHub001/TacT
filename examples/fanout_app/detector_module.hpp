#ifndef REFACTOR_EXAMPLES_FANOUT_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_FANOUT_APP_DETECTOR_MODULE_HPP

#include <atomic>

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace fanout_app
{

struct Application;

/// 假检测：按场景描述直接给出装甲板，不跑模型。按帧号去重，重复 run 不重发。
struct DetectorModule : ckyf::Module<
                          Application,
                          ckyf::InputTrigger,
                          ckyf::InPort<ImageFrame, CamToDet>,
                          ckyf::OutPort<Detection, DetToTrack>>
{
  using Base = ckyf::Module<
    Application,
    ckyf::InputTrigger,
    ckyf::InPort<ImageFrame, CamToDet>,
    ckyf::OutPort<Detection, DetToTrack>>;

  /// @param parent 装配根
  explicit DetectorModule(Application & parent);

  std::atomic<int> runs{0};

  void run() override;

 private:
  int last_id_ = -1;
};

}  // namespace fanout_app

#endif  // REFACTOR_EXAMPLES_FANOUT_APP_DETECTOR_MODULE_HPP
