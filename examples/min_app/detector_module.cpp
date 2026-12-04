#include "detector_module.hpp"

#include "application.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/memory.hpp"

namespace min_app
{

DetectionList YoloDetect::apply(
  const ImageFrame & image, const Transform & tf, const FsmState * fsm)
{
  (void)fsm;
  DetectionList out{};
  out.count = image.id + static_cast<int>(tf.yaw);
  return out;
}

DetectionList DetectProcess::apply(const ImageFrame & image, const Transform & tf)
{
  FsmState state{};
  state.n = fsm.get_or({}).n + 1;
  fsm.put(state);
  return algo.apply(image, tf, &fsm.value());
}

DetectStage::DetectStage(DetectorModule & m)
    : tact::Stage<DetectorModule>(m),
      process{m.LocalAccess::CreateLocalBus<FsmState, DetectFsm>(), algo}
{}

DetectorModule::DetectorModule(Application & app)
    : Base(app),
      gimbal(this->GlobalAccess::CreateGlobalBus<Transform, GimbalFrame>()),
      fsm(this->LocalAccess::CreateLocalBus<FsmState, DetectFsm>()),
      detect(*this)
{}

void DetectorModule::run()
{
  const ImageFrame * image = this->Port::get<CamToDet>();
  if (image == nullptr) {
    return;
  }
  auto tf_h = gimbal.at(tact::Timestamp{image->id});
  Transform tf{};
  if (tf_h) {
    tf = *tf_h->get();
  }
  this->Port::send<DetToAim>(detect.process.apply(*image, tf));
}

}  // namespace min_app
