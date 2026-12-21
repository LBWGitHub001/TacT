#ifndef TACT_EXAMPLES_ROUTER_APP_SOURCE_MODULE_HPP
#define TACT_EXAMPLES_ROUTER_APP_SOURCE_MODULE_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace router_app
{

struct Application;

template <typename Topic>
struct SourceModule : tact::Module<Application, tact::SelfTrigger, tact::TypedOutPort<Frame, Topic>>
{
  using Base = tact::Module<Application, tact::SelfTrigger, tact::TypedOutPort<Frame, Topic>>;
  using typename Base::Port;

  int next_id = 0;

  explicit SourceModule(Application & parent) : Base(parent) {}

  void run() override
  {
    this->Port::template send<Topic>(Frame{next_id});
    ++next_id;
  }
};

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_SOURCE_MODULE_HPP
