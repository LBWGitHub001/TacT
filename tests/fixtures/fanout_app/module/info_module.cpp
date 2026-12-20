#include "info_module.hpp"

#include "application.hpp"

namespace fanout_app
{

InfoPublisherModule::InfoPublisherModule(Application & parent) : Base(parent) {}

void InfoPublisherModule::run()
{
  const TargetFrame * target = this->Port::get<tact::Topic<"TelemetryTarget">>();
  if (target == nullptr || target->frame_id == last_id_) {
    return;
  }
  last_id_ = target->frame_id;
  last_valid.store(target->valid);
  last_frame.store(target->frame_id);
  frame_ids.push(target->frame_id);
  published.fetch_add(1);
}

}  // namespace fanout_app
