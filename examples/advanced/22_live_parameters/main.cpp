#include <charconv>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <variant>

#include <omniscope/omniscope.hpp>

#include "tact/tact.hpp"

namespace
{
using Host = tact::Application<>;

/// 每拍重新获取快照。只保留已经应用的数值，避免跨拍引用旧参数表。
struct GainMonitor : tact::Module<Host, tact::Timer<20>>
{
  using Module::Module;
  tact::GlobalBus<tact::ParamTable, tact::ParamTopic>::ReadOnly snapshot;
  std::optional<int> last;
  void init() override { CREATE_GLOBAL_BUS(snapshot); }
  void run() override
  {
    const auto * gain = std::get_if<int>(&snapshot.value().get("gain"));
    if (gain && last != *gain) {
      last = *gain;
      std::cout << "applied=" << *gain << std::endl;
    }
  }
};
}  // namespace

/// @param argv 依次提供 YAML 路径与控制端口。标准输入关闭或按回车后退出。
/// @return 参数错误返回 2，初始化失败返回 1。
int main(int argc, char ** argv)
{
  if (argc != 3) {
    std::cerr << "usage: omniscope_params config.yaml port\n";
    return 2;
  }
  const std::string_view text(argv[2]);
  std::uint16_t port = 0;
  auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), port);
  if (ec != std::errc{} || end != text.data() + text.size() || !port) return 2;
  Host app;
  tact::Parameter<Host> config(app, argv[1]);
  GainMonitor monitor(app);
  try {
    app.init();
    (void)std::get<int>(monitor.snapshot.value().get("gain"));
  } catch (const std::exception & error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  omniscope::RemoteLogger::Config options;
  options.control_port = port;
  options.sender_name = "tact-param-demo";
  options.enable_local = false;
  omniscope::init(options);
  std::jthread control([&] {
    std::string line;
    std::getline(std::cin, line);
    app.request_stop();
  });
  app.spin();
  control.join();
  omniscope::shutdown();
}
