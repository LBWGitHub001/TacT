#ifndef REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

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

/// 与原先 DetectorModule::run 相同的计数语义。描述父 Module 的端口，不接线。
struct YoloDetect : tact::Algorithm<
                      DetectorModule,
                      tact::InPort<ImageFrame, tact::Topic<"CamToDet">>,
                      tact::OutPort<DetectionList, tact::Topic<"DetToAim">>>,
                    IAlgorithm
{
  using Algorithm::Algorithm;
  DetectionList apply(
    const ImageFrame & image, const Transform & tf, const FsmState * fsm) override;
};

/// Process 里固定部分：取 LocalBus、调算法。
struct DetectWork
{
  tact::LocalBus<FsmState, tact::Topic<"DetectFsm">> * fsm = nullptr;
  IAlgorithm & algo;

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
struct DetectorModule : tact::Module<
                          Application,
                          tact::InputTrigger<tact::Topic<"CamToDet">>,
                          tact::InPort<ImageFrame, tact::Topic<"CamToDet">>,
                          tact::OutPort<DetectionList, tact::Topic<"DetToAim">>>
{
  using Base = tact::Module<
    Application,
    tact::InputTrigger<tact::Topic<"CamToDet">>,
    tact::InPort<ImageFrame, tact::Topic<"CamToDet">>,
    tact::OutPort<DetectionList, tact::Topic<"DetToAim">>>;

  tact::GlobalBus<Transform, tact::Topic<"GimbalFrame">> * gimbal = nullptr;
  tact::LocalBus<FsmState, tact::Topic<"DetectFsm">> * fsm = nullptr;
  Detect detect;

  /// @param app 装配根
  explicit DetectorModule(Application & app);

  void init() override;
  void run() override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
