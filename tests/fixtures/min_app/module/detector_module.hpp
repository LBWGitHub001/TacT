#ifndef REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP

#include "detection.hpp"
#include "tact/tact.hpp"
#include "types.hpp"

namespace min_app
{

struct Application;
struct DetectorModule;

/// Process 里固定部分：取 LocalBus、调算法。
struct DetectWork
{
  tact::LocalBus<FsmState, tact::Topic<"DetectionState">> * fsm = nullptr;
  IDetector & algo;

  /// @param image 当前帧
  /// @param tf 云台角
  /// @return 算法输出
  DetectionList apply(const ImageFrame & image, const Transform & tf);
};

/// 检测一步。无 Port，经 parent() 追溯 Bus。
struct Detect : tact::Process<DetectorModule>
{
  YoloDetect algo;
  DetectWork process;

  /// @param m 父 Module
  explicit Detect(DetectorModule & m);

  void init() override;
};

/// Module 层检测组件。`init()` 里 Create*Bus，run 把值交给 Process。
struct DetectorModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                                     tact::InPort<ImageFrame, tact::Topic<"RawImage">>,
                                     tact::OutPort<DetectionList, tact::Topic<"ArmorObservations">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                            tact::InPort<ImageFrame, tact::Topic<"RawImage">>,
                            tact::OutPort<DetectionList, tact::Topic<"ArmorObservations">>>;

  tact::GlobalBus<Transform, tact::Topic<"GimbalPose">> * gimbal = nullptr;
  tact::LocalBus<FsmState, tact::Topic<"DetectionState">> * fsm = nullptr;
  Detect detect;

  /// @param app 装配根
  explicit DetectorModule(Application & app);

  void init() override;
  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
