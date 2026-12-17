#include <cstdint>
#include <iostream>
#include <string>
#include <thread>
#include <utility>

#include "tact/component/application.hpp"
#include "tact/component/para_server.hpp"
#include "tact/integration/omniscope_parameters.hpp"
#include "tact/memory/memory.hpp"

namespace {
struct GainTopic {};
struct App : tact::Application<> {};
struct Gain {
  int value;
};

}  // namespace

template <>
struct YAML::convert<Gain> {
  static bool decode(const YAML::Node& node, Gain& gain) {
    if (!node.IsScalar()) return false;
    gain.value = node.as<int>();
    return true;
  }
};

namespace {
struct Parameters : tact::ParaServer<App> {
  using ParaServer::ParaServer;
  tact::LiveParameters live;

  void init() override {
    auto& gains = publish<Gain, GainTopic>(std::string("gain"));
    tact::LiveParameters::Fields<Gain> fields;
    fields.Add("value", &Gain::value, 0, 10);
    live.Register("gain", gains, std::move(fields));
  }
};

struct Consumer : tact::Module<App, tact::Timer<10>> {
  using Module::Module;

  void init() override { CREATE_GLOBAL_BUS(bus_); }

  void run() override {
    const int current = bus_.value().value;
    if (current != previous_) {
      std::cout << "applied=" << current << std::endl;
      previous_ = current;
    }
  }

 private:
  tact::GlobalBus<Gain, GainTopic>::ReadOnly bus_;
  int previous_ = -1;
};
}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) return 2;
  const int port = std::stoi(argv[2]);
  if (port <= 0 || port > 65535) return 2;

  App app;
  Parameters parameters(app);
  parameters.load_file(argv[1]);
  tact::OmniScopeParameters<App> tuning(app, parameters.live);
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
