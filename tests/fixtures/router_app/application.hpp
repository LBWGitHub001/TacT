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
  SourceModule<tact::Topic<"RawImage">> camera;
  SourceModule<tact::Topic<"PrimaryFrame">> source_a;
  SourceModule<tact::Topic<"BackupFrame">> source_b;
  tact::DataFanout<Application, Frame, tact::Topic<"RawImage">, tact::Topic<"FrameRouteMask">,
                   tact::Topic<"PreviewFrame">, tact::Topic<"RecordFrame">>
      fanout;
  tact::DataSelector<Application, Frame, tact::Topic<"SelectedFrame">,
                     tact::Topic<"FrameSelection">, tact::Topic<"PrimaryFrame">,
                     tact::Topic<"BackupFrame">>
      selector;
  SinkModule<tact::Topic<"PreviewFrame">> sink_a;
  SinkModule<tact::Topic<"RecordFrame">> sink_b;
  SinkModule<tact::Topic<"SelectedFrame">> sink;

  Application();
};

static_assert(
    tact::check_application<
        ControllerModule, SourceModule<tact::Topic<"RawImage">>,
        SourceModule<tact::Topic<"PrimaryFrame">>, SourceModule<tact::Topic<"BackupFrame">>,
        tact::DataFanout<Application, Frame, tact::Topic<"RawImage">, tact::Topic<"FrameRouteMask">,
                         tact::Topic<"PreviewFrame">, tact::Topic<"RecordFrame">>,
        tact::DataSelector<Application, Frame, tact::Topic<"SelectedFrame">,
                           tact::Topic<"FrameSelection">, tact::Topic<"PrimaryFrame">,
                           tact::Topic<"BackupFrame">>,
        SinkModule<tact::Topic<"PreviewFrame">>, SinkModule<tact::Topic<"RecordFrame">>,
        SinkModule<tact::Topic<"SelectedFrame">>>(),
    "router_app 端口必须 1-1");

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_APPLICATION_HPP
