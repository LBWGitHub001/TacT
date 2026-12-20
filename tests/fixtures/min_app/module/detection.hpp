#ifndef REFACTOR_EXAMPLES_MIN_APP_DETECTION_HPP
#define REFACTOR_EXAMPLES_MIN_APP_DETECTION_HPP

#include "types.hpp"

namespace min_app
{

/// 可替换检测算法。不绑 Bus / Memory。
struct IDetector
{
  virtual ~IDetector() = default;

  /// @param image 当前帧
  /// @param tf 当前帧对应的云台变换
  /// @param fsm 上一拍状态机；尚未 put 过为空
  /// @return 本帧检测结果
  virtual DetectionList apply(const ImageFrame & image, const Transform & tf,
                              const FsmState * fsm) = 0;
};

/// 普通 C++ 检测器。实例由业务代码持有，不参与框架注册或生命周期调度。
struct YoloDetect final : IDetector
{
  DetectionList apply(const ImageFrame & image, const Transform & tf,
                      const FsmState * fsm) override;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_DETECTION_HPP
