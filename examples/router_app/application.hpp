#ifndef TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP
#define TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP

#include "module/controller_module.hpp"
#include "module/sink_module.hpp"
#include "module/source_module.hpp"
#include "module/types.hpp"
#include "tact/tact.hpp"

namespace router_app
{

/// 控制线 + 端口分发 / 合并。成员顺序保证 spin_once 时控制先于数据、先于路由。
struct Application : tact::Application<>
{
  ControllerModule controller;
  SourceModule<tact::Topic<"Cam">> camera;
  SourceModule<tact::Topic<"InA">> source_a;
  SourceModule<tact::Topic<"InB">> source_b;
  tact::DataFanout<Application, Frame, tact::Topic<"Cam">, tact::Topic<"FanCtrl">, tact::Topic<"ToA">, tact::Topic<"ToB">> fanout;
  tact::DataSelector<Application, Frame, tact::Topic<"Picked">, tact::Topic<"SelCtrl">, tact::Topic<"InA">, tact::Topic<"InB">> selector;
  SinkModule<tact::Topic<"ToA">> sink_a;
  SinkModule<tact::Topic<"ToB">> sink_b;
  SinkModule<tact::Topic<"Picked">> sink;

  Application();
};

static_assert(
  tact::check_application<
    ControllerModule,
    SourceModule<tact::Topic<"Cam">>,
    SourceModule<tact::Topic<"InA">>,
    SourceModule<tact::Topic<"InB">>,
    tact::DataFanout<Application, Frame, tact::Topic<"Cam">, tact::Topic<"FanCtrl">, tact::Topic<"ToA">, tact::Topic<"ToB">>,
    tact::DataSelector<Application, Frame, tact::Topic<"Picked">, tact::Topic<"SelCtrl">, tact::Topic<"InA">, tact::Topic<"InB">>,
    SinkModule<tact::Topic<"ToA">>,
    SinkModule<tact::Topic<"ToB">>,
    SinkModule<tact::Topic<"Picked">>>(),
  "router_app 端口必须 1-1");

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP
