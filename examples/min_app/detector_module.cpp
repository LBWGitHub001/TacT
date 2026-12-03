#include "detector_module.hpp"

#include "application.hpp"
#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"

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
  const FsmState * prev = fsm.get();
  state.n = (prev == nullptr ? 0 : prev->n) + 1;
  fsm.put(ckyf::DataHandle<FsmState>(state));
  return algo.apply(image, tf, fsm.get());
}

DetectStage::DetectStage(DetectorModule & m)
    : ckyf::Stage<DetectorModule>(m),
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
  auto tf_h = gimbal.at(ckyf::Timestamp{image->id});
  Transform tf{};
  if (tf_h) {
    tf = *tf_h->get();
  }
  this->Port::send<DetToAim>(detect.process.apply(*image, tf));
}

}  // namespace min_app
