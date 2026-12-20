#ifndef REFACTOR_EXAMPLES_MIN_APP_CAMERA_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_CAMERA_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace min_app
{

struct Application;

/// 自触发相机。两路下游用两个 Topic，各 send 一次。
struct CameraModule : tact::Module<Application, tact::SelfTrigger,
                                   tact::OutPort<ImageFrame, tact::Topic<"RawImage">>,
                                   tact::OutPort<ImageFrame, tact::Topic<"RecordImage">>>
{
  using Base = tact::Module<Application, tact::SelfTrigger,
                            tact::OutPort<ImageFrame, tact::Topic<"RawImage">>,
                            tact::OutPort<ImageFrame, tact::Topic<"RecordImage">>>;

  /// @param parent 装配根
  explicit CameraModule(Application & parent);

  int next_id = 0;

  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_CAMERA_MODULE_HPP
