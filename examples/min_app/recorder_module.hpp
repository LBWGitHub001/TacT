#ifndef REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

struct Application;

/// 只收相机录制路。
struct RecorderModule : refactor::Module<
                          Application,
                          refactor::InputTrigger,
                          refactor::InPort<ImageFrame, CamToRec>>
{
  using Base =
    refactor::Module<Application, refactor::InputTrigger, refactor::InPort<ImageFrame, CamToRec>>;

  /// @param parent 装配根
  explicit RecorderModule(Application & parent);

  int last_id = -1;

  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP
