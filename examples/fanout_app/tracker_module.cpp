#include "tracker_module.hpp"

#include "application.hpp"
#include "tact/tact.hpp"

namespace fanout_app
{

TrackerModule::TrackerModule(Application & parent) : Base(parent) {}

void TrackerModule::init()
{
  fsm_ = &this->LocalAccess::CreateLocalBus<TrackFsmState, TrackFsm>();
}

TrackFsmState TrackerModule::step(TrackFsmState s, bool has_armor)
{
  switch (s.state) {
    case TrackState::Lost:
      if (has_armor) {
        s.state = TrackState::Detecting;
        s.detect_count = 1;
        s.lost_count = 0;
      }
      break;
    case TrackState::Detecting:
      if (has_armor) {
        if (++s.detect_count >= kDetectConfirm) {
          s.state = TrackState::Tracking;
        }
      } else {
        s = TrackFsmState{};
      }
      break;
    case TrackState::Tracking:
      if (!has_armor) {
        s.state = TrackState::TempLost;
        s.lost_count = 1;
      }
      break;
    case TrackState::TempLost:
      if (has_armor) {
        s.state = TrackState::Tracking;
        s.lost_count = 0;
      } else if (++s.lost_count >= kTempLostMax) {
        s = TrackFsmState{};
      }
      break;
  }
  return s;
}

TrackState TrackerModule::state() const
{
  return fsm_->get_or({}).state;
}

void TrackerModule::run()
{
  const Detection * det = this->Port::get<DetToTrack>();
  if (det == nullptr || det->frame_id == last_id_) {
    return;
  }
  last_id_ = det->frame_id;
  runs.fetch_add(1);

  const TrackFsmState next = step(fsm_->get_or({}), det->count > 0);
  fsm_->put(next);

  if (det->count > 0) {
    last_target_.yaw = det->yaw;
    last_target_.pitch = det->pitch;
    last_target_.distance = det->distance;
  }

  TargetFrame out{};
  out.frame_id = det->frame_id;
  out.state = next.state;
  out.valid = next.state == TrackState::Tracking || next.state == TrackState::TempLost;
  if (out.valid) {
    out.yaw = last_target_.yaw;
    out.pitch = last_target_.pitch;
    out.distance = last_target_.distance;
  }

  // 一对多：三个 Topic，三次显式 send。
  this->Port::send<TrackToPlan>(out);
  this->Port::send<TrackToInfo>(out);
  this->Port::send<TrackToDebug>(out);
  sent_ids.push(out.frame_id);
}

}  // namespace fanout_app
