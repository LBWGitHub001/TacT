#ifndef REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP

#include "framework/memory/bus.hpp"
#include "framework/memory/local_bus.hpp"
#include "framework/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

struct Application;
struct DetectorModule;

/// 可替换检测算法。不绑 Bus / Memory。
struct IAlgorithm
{
  virtual ~IAlgorithm() = default;

  /// @param image 当前帧
  /// @param tf 云台；空则 yaw 当 0
  /// @param fsm 上一拍状态机；尚未 put 过为空
  virtual DetectionList apply(
    const ImageFrame & image, const Transform & tf, const FsmState * fsm) = 0;
};

/// 与原先 DetectorModule::run 相同的计数语义。
struct YoloDetect : IAlgorithm
{
  DetectionList apply(
    const ImageFrame & image, const Transform & tf, const FsmState * fsm) override;
};

/// Stage 里固定部分：取 LocalBus、调算法。
struct DetectProcess
{
  refactor::LocalBus<FsmState, DetectFsm> & fsm;
  IAlgorithm & algo;

  /// @param image 当前帧
  /// @param tf 云台角
  /// @return 算法输出
  DetectionList apply(const ImageFrame & image, const Transform & tf);
};

/// 检测一步。无 Port，经 parent() 追溯 Bus。
struct DetectStage : refactor::Stage<DetectorModule>
{
  YoloDetect algo;
  DetectProcess process;

  /// @param m 父 Module
  explicit DetectStage(DetectorModule & m);
};

/// Module 层检测组件。构造期 Create*Bus，run 把值交给 Process。
struct DetectorModule : refactor::Module<
                          Application,
                          refactor::InputTrigger,
                          refactor::InPort<ImageFrame, CamToDet>,
                          refactor::OutPort<DetectionList, DetToAim>>
{
  using Base = refactor::Module<
    Application,
    refactor::InputTrigger,
    refactor::InPort<ImageFrame, CamToDet>,
    refactor::OutPort<DetectionList, DetToAim>>;

  refactor::GlobalBus<Transform, GimbalFrame> & gimbal;
  refactor::LocalBus<FsmState, DetectFsm> & fsm;
  DetectStage detect;

  /// @param app 装配根
  explicit DetectorModule(Application & app);

  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
