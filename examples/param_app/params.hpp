#ifndef REFACTOR_EXAMPLES_PARAM_APP_PARAMS_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_PARAMS_HPP

#include <string>
#include <vector>

#include <yaml-cpp/yaml.h>

namespace param_app
{

struct SourceCfg {};
struct EkfCfg {};
struct AppCfg {};

struct SourceParams
{
  double amplitude = 0;
  double hertz = 0;
  double offset = 0;
};

struct EkfParams
{
  double r_yaw = 0;
  double radius = 0;
  std::vector<int> ids;
};

struct AppParams
{
  std::string name;
  bool enabled = false;
  int retry = 0;
};

}  // namespace param_app

namespace YAML
{

template <>
struct convert<param_app::SourceParams>
{
  static bool decode(const Node & node, param_app::SourceParams & out)
  {
    if (!node.IsMap()) {
      return false;
    }
    out.amplitude = node["amplitude"].as<double>();
    out.hertz = node["hertz"].as<double>();
    out.offset = node["offset"].as<double>();
    return true;
  }
};

template <>
struct convert<param_app::EkfParams>
{
  static bool decode(const Node & node, param_app::EkfParams & out)
  {
    if (!node.IsMap()) {
      return false;
    }
    out.r_yaw = node["r_yaw"].as<double>();
    out.radius = node["outpost"]["radius"].as<double>();
    out.ids = node["outpost"]["ids"].as<std::vector<int>>();
    return true;
  }
};

template <>
struct convert<param_app::AppParams>
{
  static bool decode(const Node & node, param_app::AppParams & out)
  {
    if (!node.IsMap()) {
      return false;
    }
    out.name = node["name"].as<std::string>();
    out.enabled = node["enabled"].as<bool>();
    out.retry = node["retry"].as<int>();
    return true;
  }
};

}  // namespace YAML

#endif  // REFACTOR_EXAMPLES_PARAM_APP_PARAMS_HPP
