#include "tact/tact.hpp"

#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "gtest/gtest.h"

#ifndef PARAM_TEST_YAML
#error "PARAM_TEST_YAML 由 tests/CMakeLists.txt 传入"
#endif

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
  tact::Parameter<Host> parameter;

  explicit Host(std::string source) : parameter(*this, std::move(source)) {}
};

struct Reader : tact::Module<Host, tact::SelfTrigger>
{
  using Bus = tact::GlobalBus<tact::ParamTable, tact::Topic<"ParamTopic">>;

  explicit Reader(Host & host) : Module(host) {}

  void init() override { CREATE_GLOBAL_BUS(parameter_); }

  Bus::ReadOnly parameter_;
};

}  // namespace

TEST(ParamTable, FlattenYamlAndFreezeKeys)
{
  const YAML::Node node = YAML::Load(kYaml);
  auto table = tact::ParamTable::from_yaml(node);
  EXPECT_EQ(std::get<int>(table.get("roi.x")), 420);
  EXPECT_EQ(std::get<double>(table.get("ekf.m_ax")), 12.5);
  EXPECT_TRUE(std::get<bool>(table.get("ekf.enable_ego_acc")));
  EXPECT_EQ(std::get<std::vector<double>>(table.get("ekf.normal.p0")).size(), 2u);
  EXPECT_EQ(std::get<double>(table.get("fire_thresh")), 0.03125);
  EXPECT_EQ(std::get<std::string>(table.get("enemy_color")), "blue");
  EXPECT_EQ(std::get<std::string>(table.get("classify_model")), "assets/tiny_resnet.onnx");
  EXPECT_EQ(std::get<std::vector<double>>(table.get("Q_yaw"))[0], 9e6);
  EXPECT_EQ(table.generation(), 0u);
  EXPECT_EQ(std::get<int>(table.get("yaw_offset")), 2);

  table.set("fire_thresh", 0.01);
  EXPECT_EQ(std::get<double>(table.get("fire_thresh")), 0.01);
  EXPECT_EQ(table.generation(), 1u);

  table.get("fire_thresh") = 0.02;
  EXPECT_EQ(std::get<double>(table.get("fire_thresh")), 0.02);

  EXPECT_THROW(table.set("missing_key", 1.0), std::runtime_error);
  EXPECT_EQ(table.generation(), 1u);
  EXPECT_THROW(table.set("fire_thresh", true), std::runtime_error);
}

TEST(Parameter, IsModuleWithThread)
{
  static_assert(
    std::is_same_v<typename tact::Parameter<Host>::LayerType, tact::layer::Module>, "");
  static_assert(std::is_base_of_v<tact::enable_thread, tact::Parameter<Host>>, "");
}

TEST(Parameter, PublishesTableForReaders)
{
  Host host(kYaml);
  Reader a(host);
  Reader b(host);
  host.init();
  EXPECT_EQ(std::get<int>(a.parameter_.value().get("roi.x")), 420);
  EXPECT_EQ(&a.parameter_.value(), &b.parameter_.value());
  EXPECT_EQ(&a.parameter_.value().get("enemy_color"), &b.parameter_.value().get("enemy_color"));
  EXPECT_EQ(std::get<std::string>(a.parameter_.value().get("enemy_color")), "blue");
}

TEST(Parameter, FileLoadPublishesSameShape)
{
  Host host(PARAM_TEST_YAML);
  Reader reader(host);
  host.init();
  EXPECT_DOUBLE_EQ(std::get<double>(reader.parameter_.value().get("ekf.r_yaw")), 2.0);
  EXPECT_DOUBLE_EQ(std::get<double>(reader.parameter_.value().get("ekf.outpost.radius")), 0.2765);
  EXPECT_EQ(
    std::get<std::vector<double>>(reader.parameter_.value().get("ekf.outpost.ids")),
    (std::vector<double>{1, 2, 3}));
}

TEST(Parameter, YamlKeyAppearsWithoutNewDeclarations)
{
  Host host(std::string(kYaml) + "source:\n  foo: 1.25\n");
  Reader reader(host);
  host.init();
  EXPECT_DOUBLE_EQ(std::get<double>(reader.parameter_.value().get("source.foo")), 1.25);
}

TEST(Parameter, MissingKeyThrows)
{
  Host host(kYaml);
  Reader reader(host);
  host.init();
  EXPECT_THROW(reader.parameter_.value().get("missing"), std::runtime_error);
}

TEST(Parameter, BadPathThrowsBeforePublish)
{
  Host host("/definitely/not/here.yaml");
  Reader reader(host);
  EXPECT_THROW(host.init(), YAML::Exception);
}

TEST(Parameter, ViewShowsModuleAndTableBus)
{
  Host host(kYaml);
  Reader reader(host);
  host.init();
  const std::string view = host.struct_for_view();
  EXPECT_NE(view.find("Parameter"), std::string::npos);
  EXPECT_NE(view.find("ParamTopic"), std::string::npos);
  EXPECT_NE(view.find("\"thread\""), std::string::npos);
}
