#ifndef TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP
#define TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP

#include "module/controller_module.hpp"
#include "module/sink_module.hpp"
#include "module/source_module.hpp"
#include "module/topics.hpp"
#include "tact/tact.hpp"

namespace router_app
{

/// 控制线 + 端口分发 / 合并。成员顺序保证 spin_once 时控制先于数据、先于路由。
struct Application : tact::Application<>
{
  ControllerModule controller;
  SourceModule<Cam> camera;
  SourceModule<InA> source_a;
  SourceModule<InB> source_b;
  tact::DataFanout<Application, Frame, Cam, FanCtrl, ToA, ToB> fanout;
  tact::DataSelector<Application, Frame, Picked, SelCtrl, InA, InB> selector;
  SinkModule<ToA> sink_a;
  SinkModule<ToB> sink_b;
  SinkModule<Picked> sink;

  Application();
};

static_assert(
  tact::check_application<
    ControllerModule,
    SourceModule<Cam>,
    SourceModule<InA>,
    SourceModule<InB>,
    tact::DataFanout<Application, Frame, Cam, FanCtrl, ToA, ToB>,
    tact::DataSelector<Application, Frame, Picked, SelCtrl, InA, InB>,
    SinkModule<ToA>,
    SinkModule<ToB>,
    SinkModule<Picked>>(),
  "router_app 端口必须 1-1");

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP
