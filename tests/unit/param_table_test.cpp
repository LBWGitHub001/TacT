#include "tact/component/param_table.hpp"

#include <cmath>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "gtest/gtest.h"
#include "tact/component/module.hpp"
#include "tact/component/param_table_module.hpp"
#include "tact/component/param_table_server.hpp"
#include "tact/memory/memory.hpp"

namespace
{

const char * kYaml = R"(
roi:
  x: 420
  y: 50
ekf:
  m_ax: 12.5
  enable_ego_acc: true
  normal:
    p0: [1, 0.5]
fire_thresh: 0.03125
yaw_offset: 2
enemy_color: blue
classify_model: assets/tiny_resnet.onnx
Q_yaw: [9e6, 0]
)";

struct Host : tact::Application<>
{
  tact::ParamTableServer<Host> server;
  tact::ParamTableModule<Host> tuner;

  Host() : server(*this, kYaml), tuner(*this) {}
};

}  // namespace

TEST(ParamTable, FlattenYamlAndFreezeKeys)
{
  const YAML::Node node = YAML::Load(kYaml);
  auto table = tact::ParamTable::from_yaml(node);
  EXPECT_EQ(table.get<int>("roi.x"), 420);
  EXPECT_EQ(table.get<double>("ekf.m_ax"), 12.5);
  EXPECT_TRUE(table.get<bool>("ekf.enable_ego_acc"));
  EXPECT_EQ(table.get<std::vector<double>>("ekf.normal.p0").size(), 2u);
  EXPECT_EQ(table.get<double>("fire_thresh"), 0.03125);
  EXPECT_EQ(table.get<std::string>("enemy_color"), "blue");
  EXPECT_EQ(table.get<std::string>("classify_model"), "assets/tiny_resnet.onnx");
  EXPECT_EQ(table.get<std::vector<double>>("Q_yaw")[0], 9e6);
  EXPECT_EQ(table.generation(), 0u);
  EXPECT_NEAR(table.get<double>("yaw_offset"), 2.0, 1e-12);

  table.set("fire_thresh", 0.01);
  EXPECT_EQ(table.get<double>("fire_thresh"), 0.01);
  EXPECT_EQ(table.generation(), 1u);

  EXPECT_THROW(table.set("missing_key", 1.0), std::runtime_error);
  EXPECT_EQ(table.generation(), 1u);
  EXPECT_THROW(table.set("fire_thresh", true), std::runtime_error);
}

TEST(ParamTableServer, IsInitialLayerAndPublishesTable)
{
  static_assert(
    std::is_same_v<typename tact::ParamTableServer<Host>::LayerType, tact::layer::Initial>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, tact::ParamTableServer<Host>>, "");
  Host host;
  host.init();
  EXPECT_EQ(host.server.table().value().get<int>("roi.x"), 420);
  EXPECT_NE(host.tuner.table, nullptr);
  EXPECT_EQ(host.tuner.table->value().get<std::string>("enemy_color"), "blue");
}

TEST(ParamTableModule, IsModuleWithTuneProcess)
{
  static_assert(
    std::is_same_v<typename tact::ParamTableModule<Host>::LayerType, tact::layer::Module>, "");
  Host host;
  host.init();
  const std::string view = host.struct_for_view();
  EXPECT_NE(view.find("ParamTableServer"), std::string::npos);
  EXPECT_NE(view.find("ParamTableModule"), std::string::npos);
  EXPECT_NE(view.find("ParamTableTune"), std::string::npos);
  EXPECT_NE(view.find("ParamTableTopic"), std::string::npos);
}
