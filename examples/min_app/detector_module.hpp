#ifndef REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP

#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

template <typename App>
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
    const ImageFrame & image, const Transform & tf, const FsmState * fsm) override
  {
    (void)fsm;
    DetectionList out{};
    out.count = image.id + static_cast<int>(tf.yaw);
    return out;
  }
};

/// Stage 里固定部分：取 LocalBus、调算法。
struct DetectProcess
{
  refactor::LocalBus<FsmState, DetectFsm> & fsm;
  IAlgorithm & algo;

  DetectionList apply(const ImageFrame & image, const Transform & tf)
  {
    FsmState state{};
    const FsmState * prev = fsm.get();
    state.n = (prev == nullptr ? 0 : prev->n) + 1;
    fsm.put(refactor::DataHandle<FsmState>(state));
    return algo.apply(image, tf, fsm.get());
  }
};

/// 检测一步。无 Port，经 parent() 追溯 Bus。
///
/// @tparam App App 层组件
template <typename App>
struct DetectStage : refactor::Stage<DetectorModule<App>>
{
  YoloDetect algo;
  DetectProcess process;

  /// @param m 父 Module
  explicit DetectStage(DetectorModule<App> & m)
      : refactor::Stage<DetectorModule<App>>(m),
        process{m.template CreateLocalBus<FsmState, DetectFsm>(), algo}
  {}
};

/// Module 层检测组件。构造期 Create*Bus，run 把值交给 Process。
///
/// @tparam App App 层组件
template <typename App>
struct DetectorModule : refactor::Module<
                          App,
                          refactor::InputTrigger,
                          refactor::InPort<ImageFrame, CamToDet>,
                          refactor::OutPort<DetectionList, DetToAim>>
{
  using Base = refactor::Module<
    App,
    refactor::InputTrigger,
    refactor::InPort<ImageFrame, CamToDet>,
    refactor::OutPort<DetectionList, DetToAim>>;

  refactor::GlobalBus<Transform, GimbalFrame> & gimbal;
  refactor::LocalBus<FsmState, DetectFsm> & fsm;
  DetectStage<App> detect;

  /// @param app 装配根
  explicit DetectorModule(App & app)
      : Base(app),
        gimbal(this->template CreateGlobalBus<Transform, GimbalFrame>()),
        fsm(this->template CreateLocalBus<FsmState, DetectFsm>()),
        detect(*this)
  {}

  void run() override
  {
    const ImageFrame * image = this->template get<CamToDet>();
    if (image == nullptr) {
      return;
    }
    auto tf_h = gimbal.at(refactor::Timestamp{image->id});
    Transform tf{};
    if (tf_h) {
      tf = *tf_h->get();
    }
    this->template send<DetToAim>(detect.process.apply(*image, tf));
  }
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_DETECTOR_MODULE_HPP
