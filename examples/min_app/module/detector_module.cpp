#include "detector_module.hpp"

#include "application.hpp"
#include "tact/tact.hpp"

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

DetectionList DetectWork::apply(const ImageFrame & image, const Transform & tf)
{
  FsmState state{};
  state.n = fsm->get_or({}).n + 1;
  fsm->put(state);
  return algo.apply(image, tf, &fsm->value());
}

Detect::Detect(DetectorModule & m)
    : tact::Process<DetectorModule>(m), algo(m), process{nullptr, algo}
{}

void Detect::init()
{
  CREATE_LOCAL_BUS(process.fsm);
}

DetectorModule::DetectorModule(Application & app) : Base(app), detect(*this) {}

void DetectorModule::init()
{
  CREATE_GLOBAL_BUS(gimbal);
  CREATE_LOCAL_BUS(fsm);
}

void DetectorModule::run()
{
  const ImageFrame * image = this->Port::get<tact::Topic<"RawImage">>();
  if (image == nullptr) {
    return;
  }
  auto tf_h = gimbal->at(tact::Timestamp{image->id});
  Transform tf{};
  if (tf_h) {
    tf = *tf_h->get();
  }
  this->Port::send<tact::Topic<"ArmorObservations">>(detect.process.apply(*image, tf));
}

}  // namespace min_app
