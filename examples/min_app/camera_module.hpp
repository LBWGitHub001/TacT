#ifndef REFACTOR_EXAMPLES_MIN_APP_CAMERA_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_CAMERA_MODULE_HPP

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

/// 自触发相机。两路下游用两个 Topic，各 send 一次。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct CameraModule : refactor::Module<
                        App,
                        refactor::SelfTrigger,
                        refactor::OutPort<ImageFrame, CamToDet>,
                        refactor::OutPort<ImageFrame, CamToRec>>
{
  using Base = refactor::Module<
    App,
    refactor::SelfTrigger,
    refactor::OutPort<ImageFrame, CamToDet>,
    refactor::OutPort<ImageFrame, CamToRec>>;
  using Base::Base;

  int next_id = 0;

  void run() override
  {
    ImageFrame frame{next_id++};
    this->template send<CamToDet>(frame);
    this->template send<CamToRec>(frame);
  }
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_CAMERA_MODULE_HPP
