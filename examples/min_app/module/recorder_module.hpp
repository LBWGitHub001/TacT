#ifndef REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace min_app
{

struct Application;

/// 只收相机录制路。
struct RecorderModule : tact::Module<
                          Application,
                          tact::InputTrigger<tact::Topic<"CamToRec">>,
                          tact::InPort<ImageFrame, tact::Topic<"CamToRec">>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<tact::Topic<"CamToRec">>, tact::InPort<ImageFrame, tact::Topic<"CamToRec">>>;

  /// @param parent 装配根
  explicit RecorderModule(Application & parent);

  int last_id = -1;

  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP
