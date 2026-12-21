#ifndef TACT_EXAMPLES_ROUTER_APP_SINK_MODULE_HPP
#define TACT_EXAMPLES_ROUTER_APP_SINK_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace router_app
{

struct Application;

template <typename Topic>
struct SinkModule : tact::Module<
                      Application,
                      tact::InputTrigger<Topic>,
                      tact::TypedInPort<Frame, Topic>>
{
  using Base =
    tact::Module<Application, tact::InputTrigger<Topic>, tact::TypedInPort<Frame, Topic>>;
  using typename Base::Port;

  int last_id = -1;
  int count = 0;

  explicit SinkModule(Application & parent) : Base(parent) {}

  void run() override
  {
    const Frame * frame = this->Port::template get<Topic>();
    if (frame == nullptr || frame->id == last_id) {
      return;
    }
    last_id = frame->id;
    ++count;
  }
};

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_SINK_MODULE_HPP
