#include "application.hpp"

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

}  // namespace

Application::Application()
: parameter(*this, kBuiltinYaml), source(*this), filter(*this), sink(*this)
{
}

Application::Application(const std::string & config_path)
: parameter(*this, config_path), source(*this), filter(*this), sink(*this)
{
}

}  // namespace param_app
