#ifndef REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP
#define REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP

#include "framework/module/module.hpp"
#include "topics.hpp"

namespace min_app
{

/// 只收相机录制路。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct RecorderModule : refactor::Module<
                          App,
                          refactor::InputTrigger,
                          refactor::InPort<ImageFrame, CamToRec>>
{
  using Base = refactor::Module<App, refactor::InputTrigger, refactor::InPort<ImageFrame, CamToRec>>;
  using Base::Base;

  int last_id = -1;

  void run() override
  {
    const ImageFrame * image = this->template get<CamToRec>();
    if (image != nullptr) {
      last_id = image->id;
    }
  }
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_RECORDER_MODULE_HPP
