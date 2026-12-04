#include <stdexcept>
#include <string>
#include <vector>

#include <type_traits>

#include "tact/component/module.hpp"
#include "tact/component/para_server.hpp"
#include "tact/core/plugin/enable_thread.hpp"
#include "tact/memory/memory.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "gtest/gtest.h"

#ifndef PARAM_TEST_YAML
#error "PARAM_TEST_YAML 由 tests/CMakeLists.txt 传入"
#endif

namespace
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

struct Host : tact::Application<>
{
  tact::ParaServer<Host> server;

  Host() : server(*this) {}
};

struct SourceReader : tact::Module<Host, tact::SelfTrigger>
{
  using Bus = tact::GlobalBus<SourceParams, SourceCfg>;

  explicit SourceReader(Host & host) : Module(host) {}

  void init() override
  {
    CREATE_GLOBAL_BUS(parameter_);
  }

  Bus::ReadOnly parameter_;
};

void publish_builtin(Host & host)
{
  host.server.load_text(
    "source:\n"
    "  amplitude: 1.0\n"
    "  hertz: 5.0\n"
    "  offset: 0.25\n"
    "ekf:\n"
    "  r_yaw: 0.5\n"
    "  outpost:\n"
    "    radius: 0.2765\n"
    "    ids: [1, 2, 3]\n"
    "retry: 3\n"
    "enabled: true\n"
    "name: param_app\n",
    "<builtin>");
  host.server.publish<SourceParams, SourceCfg>("source");
  host.server.publish<EkfParams, EkfCfg>("ekf");
  host.server.publish<AppParams, AppCfg>("");
}

}  // namespace

namespace YAML
{

template <>
struct convert<SourceParams>
{
  static bool decode(const Node & node, SourceParams & out)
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
struct convert<EkfParams>
{
  static bool decode(const Node & node, EkfParams & out)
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
struct convert<AppParams>
{
  static bool decode(const Node & node, AppParams & out)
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

namespace
{

TEST(ParaServer, IsInitialLayerWithoutThread)
{
  static_assert(std::is_same_v<typename tact::ParaServer<Host>::LayerType, tact::layer::Initial>, "");
  static_assert(std::is_base_of_v<tact::Initial<Host>, tact::ParaServer<Host>>, "");
  static_assert(std::is_base_of_v<tact::Parameter<Host>, tact::ParaServer<Host>>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, tact::ParaServer<Host>>, "");
  static_assert(!std::is_base_of_v<tact::thread_capability, tact::ParaServer<Host>>, "");
  Host host;
  host.init();
  const std::string view = host.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Initial\""), std::string::npos);
  EXPECT_EQ(view.find("\"thread\""), std::string::npos);
}

TEST(ParaServer, InitMemoryBusesInView)
{
  Host host;
  SourceReader reader(host);
  publish_builtin(host);
  host.init();
  const std::string view = host.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Initial\""), std::string::npos);
  EXPECT_NE(view.find("\"kind\": \"bus\""), std::string::npos);
  EXPECT_NE(view.find("\"scope\": \"global\""), std::string::npos);
  EXPECT_NE(view.find("SourceCfg"), std::string::npos);
}

TEST(ParaServer, PublishesReadOnlyLatest)
{
  Host host;
  SourceReader reader(host);
  publish_builtin(host);
  host.init();

  const SourceParams & params = reader.parameter_.value();
  EXPECT_DOUBLE_EQ(params.amplitude, 1.0);
  EXPECT_DOUBLE_EQ(params.hertz, 5.0);
  EXPECT_DOUBLE_EQ(params.offset, 0.25);
  EXPECT_EQ(reader.parameter_.latest(), &params);

  const auto & ekf = host.CreateGlobalBus<EkfParams, EkfCfg>().value();
  EXPECT_DOUBLE_EQ(ekf.r_yaw, 0.5);
  EXPECT_DOUBLE_EQ(ekf.radius, 0.2765);
  EXPECT_EQ(ekf.ids, (std::vector<int>{1, 2, 3}));

  const auto & app = host.CreateGlobalBus<AppParams, AppCfg>().value();
  EXPECT_EQ(app.name, "param_app");
  EXPECT_TRUE(app.enabled);
  EXPECT_EQ(app.retry, 3);
}

TEST(ParaServer, TwoReadersShareOneObject)
{
  Host host;
  SourceReader a(host);
  SourceReader b(host);
  publish_builtin(host);
  host.init();
  EXPECT_EQ(&a.parameter_.value(), &b.parameter_.value());
}

TEST(ParaServer, FileLoadPublishesSameShape)
{
  Host host;
  host.server.load_file(PARAM_TEST_YAML);
  host.server.publish<EkfParams, EkfCfg>("ekf");
  const auto & ekf = host.CreateGlobalBus<EkfParams, EkfCfg>().value();
  EXPECT_DOUBLE_EQ(ekf.r_yaw, 2.0);
  EXPECT_DOUBLE_EQ(ekf.radius, 0.2765);
  EXPECT_EQ(ekf.ids, (std::vector<int>{1, 2, 3}));
}

TEST(ParaServer, MissingKeyAndTypeMismatchThrow)
{
  Host host;
  publish_builtin(host);
  EXPECT_THROW((host.server.publish<SourceParams, SourceCfg>("missing")), std::runtime_error);
  EXPECT_THROW((host.server.publish<int, SourceCfg>("source")), std::runtime_error);
}

TEST(ParaServer, BadPathThrowsBeforePublish)
{
  Host host;
  EXPECT_THROW(host.server.load_file("/definitely/not/here.yaml"), std::runtime_error);
  EXPECT_THROW((host.server.publish<SourceParams, SourceCfg>("source")), std::runtime_error);
}

TEST(ParaServer, ValueThrowsBeforePublish)
{
  Host host;
  SourceReader reader(host);
  host.init();
  EXPECT_EQ(reader.parameter_.latest(), nullptr);
  EXPECT_THROW(reader.parameter_.value(), std::logic_error);
}

}  // namespace
