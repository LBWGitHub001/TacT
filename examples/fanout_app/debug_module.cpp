#include "debug_module.hpp"

#include <chrono>
#include <thread>

#include "application.hpp"
#include "framework/core/data/timestamp.hpp"
#include "framework/preset/memory/memory.hpp"

namespace fanout_app
{

DebugPlotModule::DebugPlotModule(Application & parent)
    : Base(parent), images_(this->GlobalAccess::CreateGlobalBus<ImageFrame, ImageByTime>())
{}

void DebugPlotModule::run()
{
  const TargetFrame * target = this->Port::get<TrackToDebug>();
  if (target == nullptr || target->frame_id == last_id_) {
    return;
  }
  if (last_id_ >= 0 && target->frame_id > last_id_ + 1) {
    skipped.fetch_add(target->frame_id - last_id_ - 1);
  }
  last_id_ = target->frame_id;

  if (images_.at(tact::Timestamp{target->frame_id}).has_value()) {
    image_hits.fetch_add(1);
  } else {
    image_misses.fetch_add(1);
  }

  const int cost = cost_ms.load();
  if (cost > 0) {
    std::this_thread::sleep_for(std::chrono::milliseconds(cost));
  }

  last_state.store(static_cast<int>(target->state));
  last_frame.store(target->frame_id);
  frame_ids.push(target->frame_id);
  plotted.fetch_add(1);
}

}  // namespace fanout_app
