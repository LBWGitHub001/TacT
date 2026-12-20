#include <cstdint>
#include <iostream>
#include <string>
#include <thread>
#include <utility>
#include <variant>

#include <omniscope/omniscope.hpp>

#include "tact/tact.hpp"

namespace
{
struct App : tact::Application<>
{
};

struct Consumer : tact::Module<App, tact::Timer<10>>
{
  using Module::Module;

  void init() override
  {
    CREATE_GLOBAL_BUS(bus_);
    gain_ = &bus_.value().get("gain");
  }

  void run() override
  {
    gain_ = &bus_.value().get("gain");
    const int current = std::get<int>(*gain_);
    if (current != previous_) {
      std::cout << "applied=" << current << std::endl;
      previous_ = current;
    }
  }

private:
  tact::GlobalBus<tact::ParamTable, tact::Topic<"ParamTopic">>::ReadOnly bus_;
  const tact::ParameterValue * gain_ = nullptr;
  int previous_ = -1;
};
}  // namespace

int main(int argc, char ** argv)
{
  if (argc != 3) {
    return 2;
  }
  const int port = std::stoi(argv[2]);
  if (port <= 0 || port > 65535) {
    return 2;
  }

  App app;
  tact::Parameter<App> parameters(app, argv[1]);
  Consumer consumer(app);
  app.init();
  omniscope::RemoteLogger::Config config;
  config.control_port = static_cast<std::uint16_t>(port);
  config.sender_name = "tact-param-demo";
  config.enable_local = false;
  omniscope::init(config);

  std::thread spin([&] { app.spin(); });
  std::string input;
  std::getline(std::cin, input);
  app.request_stop();
  spin.join();
  omniscope::shutdown();
}
