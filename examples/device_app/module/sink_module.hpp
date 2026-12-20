#ifndef TACT_EXAMPLES_DEVICE_APP_SINK_MODULE_HPP
#define TACT_EXAMPLES_DEVICE_APP_SINK_MODULE_HPP

#include <atomic>

#include "tact/tact.hpp"
#include "types.hpp"

namespace device_app
{

struct Application;

struct SinkModule : tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                                 tact::InPort<Frame, tact::Topic<"RawImage">>>
{
  using Base = tact::Module<Application, tact::InputTrigger<tact::Topic<"RawImage">>,
                            tact::InPort<Frame, tact::Topic<"RawImage">>>;

  std::atomic<int> last_id{-1};
  std::atomic<int> count{0};

  explicit SinkModule(Application & parent) : Base(parent) {}

  void run() override
  {
    const Frame * frame = this->Port::template get<tact::Topic<"RawImage">>();
    if (frame == nullptr || frame->id == last_id.load()) {
      return;
    }
    last_id.store(frame->id);
    count.fetch_add(1);
  }
};

}  // namespace device_app

#endif  // TACT_EXAMPLES_DEVICE_APP_SINK_MODULE_HPP
