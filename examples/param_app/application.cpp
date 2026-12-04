#include "application.hpp"

#include "params.hpp"

namespace param_app
{
namespace
{

constexpr const char * kBuiltinYaml = R"(
source:
  amplitude: 1.0
  hertz: 5.0
  offset: 0.0
ekf:
  r_yaw: 0.5
  outpost:
    radius: 0.2765
    ids: [1, 2, 3]
retry: 3
enabled: true
name: param_app
)";

void publish_all(Server & server)
{
  server.publish<SourceParams, SourceCfg>("source");
  server.publish<EkfParams, EkfCfg>("ekf");
  server.publish<AppParams, AppCfg>("");
}

}  // namespace

Server::Server(Application & app) : tact::ParaServer<Application>(app) {}

Server::Server(Application & app, const std::string & path)
    : tact::ParaServer<Application>(app), path_(path)
{}

void Server::init()
{
  if (path_.empty()) {
    load_text(kBuiltinYaml, "<builtin>");
  } else {
    load_file(path_);
  }
  publish_all(*this);
}

Application::Application() : server(*this), source(*this), filter(*this), sink(*this) {}

Application::Application(const std::string & config_path)
    : server(*this, config_path), source(*this), filter(*this), sink(*this)
{}

}  // namespace param_app
