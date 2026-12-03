#ifndef REFACTOR_EXAMPLES_PORT_LINE_APPLICATION_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_APPLICATION_HPP

#include "convolve_module.hpp"
#include "framework/check/check_application.hpp"
#include "framework/plugin/plugin.hpp"
#include "generate_module.hpp"
#include "lowpass_module.hpp"

namespace port_line
{

/// 纯 Port 线性链：计时源 → 低通 → 卷积打印。不创建 Bus。
struct Application : refactor::Application<>
{
  GenerateModule generate;
  LowPassModule lowpass;
  ConvolveModule convolve;

  Application();
};

static_assert(
  refactor::check_application<GenerateModule, LowPassModule, ConvolveModule>(),
  "port_line 端口必须 1-1");

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_APPLICATION_HPP
