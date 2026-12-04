#ifndef REFACTOR_EXAMPLES_PORT_LINE_APPLICATION_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_APPLICATION_HPP

#include "convolve_module.hpp"
#include "framework/core/check/check_application.hpp"
#include "framework/preset/module/application.hpp"
#include "generate_module.hpp"
#include "lowpass_module.hpp"

namespace port_line
{

/// 纯 Port 线性链：计时源 → 低通 → 卷积打印。不创建 Bus。
struct Application : tact::Application<>
{
  GenerateModule generate;
  LowPassModule lowpass;
  ConvolveModule convolve;

  Application();
};

static_assert(
  tact::check_application<GenerateModule, LowPassModule, ConvolveModule>(),
  "port_line 端口必须 1-1");

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_APPLICATION_HPP
