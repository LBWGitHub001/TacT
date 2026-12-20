#ifndef TACT_EXAMPLES_ROUTER_APP_CONTROLLER_MODULE_HPP
#define TACT_EXAMPLES_ROUTER_APP_CONTROLLER_MODULE_HPP

#include <atomic>
#include <cstdint>

#include "tact/tact.hpp"
#include "types.hpp"

namespace router_app
{

struct Application;

/// 持有线程的控制 Module。每拍 send 当前 mask / index（当作时钟）。
struct ControllerModule
    : tact::Module<Application, tact::SelfTrigger,
                   tact::OutPort<tact::FanoutControl, tact::Topic<"FrameRouteMask">>,
                   tact::OutPort<tact::SelectorControl, tact::Topic<"FrameSelection">>>
{
  using Base = tact::Module<Application, tact::SelfTrigger,
                            tact::OutPort<tact::FanoutControl, tact::Topic<"FrameRouteMask">>,
                            tact::OutPort<tact::SelectorControl, tact::Topic<"FrameSelection">>>;

  std::atomic<std::uint64_t> mask{~std::uint64_t{0}};
  std::atomic<std::size_t> index{0};

  explicit ControllerModule(Application & parent) : Base(parent) {}

  void run() override
  {
    this->Port::template send<tact::Topic<"FrameRouteMask">>(tact::FanoutControl{mask.load()});
    this->Port::template send<tact::Topic<"FrameSelection">>(tact::SelectorControl{index.load()});
  }
};

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_CONTROLLER_MODULE_HPP
