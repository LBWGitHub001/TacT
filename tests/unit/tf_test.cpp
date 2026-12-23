#include <gtest/gtest.h>

#include <chrono>
#include <cmath>

#include "tact/tact.hpp"
#include "tact/tf/tf.hpp"

namespace
{

struct Odom {};
struct Gimbal {};
struct Camera {};
struct Muzzle {};

using EdgeOdomGimbal = tact::tf::DynamicEdge<Odom, Gimbal, 8>;
using EdgeGimbalCamera = tact::tf::StaticEdge<Gimbal, Camera>;
using EdgeGimbalMuzzle = tact::tf::StaticEdge<Gimbal, Muzzle>;

using AutoAimGraph = tact::tf::TfGraph<EdgeOdomGimbal, EdgeGimbalCamera, EdgeGimbalMuzzle>;

tact::Timestamp ms(int v)
{
  return tact::Timestamp(static_cast<std::int64_t>(v) * 1000000LL);
}

TEST(TfTest, TransformSizeAndMath)
{
  static_assert(sizeof(tact::tf::Transform) == 64);
  static_assert(alignof(tact::tf::Transform) == 16);

  // 非单位四元数自动归一化
  Eigen::Quaterniond unnorm(2.0, 0.0, 0.0, 0.0);
  tact::tf::Transform t_norm(unnorm, Eigen::Vector3d(1.0, 2.0, 3.0));
  EXPECT_NEAR(t_norm.rotation.norm(), 1.0, 1e-12);

  // compose 与 inverse 互逆
  const Eigen::AngleAxisd aa(M_PI / 2.0, Eigen::Vector3d::UnitZ());
  tact::tf::Transform tf(Eigen::Quaterniond(aa), Eigen::Vector3d(1.0, 2.0, 3.0));
  tact::tf::Transform id = tf.compose(tf.inverse());
  EXPECT_NEAR(id.translation.norm(), 0.0, 1e-12);
  EXPECT_NEAR(id.rotation.angularDistance(Eigen::Quaterniond::Identity()), 0.0, 1e-12);

  // to_isometry / from_isometry 往返一致
  auto roundtrip = tact::tf::Transform::from_isometry(tf.to_isometry());
  EXPECT_NEAR((roundtrip.translation - tf.translation).norm(), 0.0, 1e-12);
  EXPECT_NEAR(roundtrip.rotation.angularDistance(tf.rotation), 0.0, 1e-12);
}

TEST(TfTest, StaticAndDynamicEdgeErrorsAndInterpolation)
{
  tact::GlobalMemoryBank bank;
  auto w_gimbal = tact::tf::transform_writer<EdgeOdomGimbal>(bank);
  auto w_cam = tact::tf::transform_writer<EdgeGimbalCamera>(bank);
  auto w_muzzle = tact::tf::transform_writer<EdgeGimbalMuzzle>(bank);

  tact::tf::TfView<AutoAimGraph> view;
  view.init(bank);

  // 同帧查询：0 跳直接返回单位变换
  auto self_res = view.lookup<Camera, Camera>(ms(0));
  EXPECT_EQ(self_res.status, tact::tf::TfStatus::Ok);
  EXPECT_NEAR(self_res.value.translation.norm(), 0.0, 1e-12);

  // 未初始化状态
  EXPECT_EQ((view.lookup<Camera, Odom>(ms(10)).status), tact::tf::TfStatus::NotInitialized);

  // 写入静态外参
  w_cam.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.1, 0.0, 0.05)));
  w_muzzle.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.2, 0.0, -0.02)));

  // 动态边尚未写入
  EXPECT_EQ((view.lookup<Camera, Odom>(ms(10)).status), tact::tf::TfStatus::NotInitialized);

  // 单样本精确命中（无除零）
  EXPECT_TRUE(w_gimbal.put(ms(10), tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.0, 0.0, 0.0))));
  EXPECT_EQ((view.lookup<Gimbal, Odom>(ms(10)).status), tact::tf::TfStatus::Ok);
  EXPECT_EQ((view.lookup<Gimbal, Odom>(ms(9)).status), tact::tf::TfStatus::TooOld);
  EXPECT_EQ((view.lookup<Gimbal, Odom>(ms(11)).status), tact::tf::TfStatus::TooNew);

  // 乱序旧时间戳被拒绝并返回 false
  EXPECT_FALSE(w_gimbal.put(ms(5), tact::tf::Transform::identity()));

  // 写入第二帧（绕 Z 轴 90 度，平移 (2, 0, 0)）
  const Eigen::Quaterniond q90(Eigen::AngleAxisd(M_PI / 2.0, Eigen::Vector3d::UnitZ()));
  EXPECT_TRUE(w_gimbal.put(ms(20), tact::tf::Transform(q90, Eigen::Vector3d(2.0, 0.0, 0.0))));

  // 中点 t=15ms 插值：绕 Z 轴 45 度，平移 (1, 0, 0)
  auto mid = view.lookup<Gimbal, Odom>(ms(15));
  ASSERT_TRUE(static_cast<bool>(mid));
  EXPECT_NEAR((mid.value.translation - Eigen::Vector3d(1.0, 0.0, 0.0)).norm(), 0.0, 1e-12);
  const Eigen::Quaterniond q45(Eigen::AngleAxisd(M_PI / 4.0, Eigen::Vector3d::UnitZ()));
  EXPECT_NEAR(mid.value.rotation.angularDistance(q45), 0.0, 1e-12);
}

TEST(TfTest, MultiHopAutoAimForwardAndLazyInverse)
{
  tact::GlobalMemoryBank bank;
  auto w_gimbal = tact::tf::transform_writer<EdgeOdomGimbal>(bank);
  auto w_cam = tact::tf::transform_writer<EdgeGimbalCamera>(bank);
  auto w_muzzle = tact::tf::transform_writer<EdgeGimbalMuzzle>(bank);

  tact::tf::TfView<AutoAimGraph> view;
  view.init(bank);

  // T_{Odom <- Gimbal}: 绕 Z 轴转 90 度，平移 (1, 0, 0)
  const Eigen::Quaterniond q90(Eigen::AngleAxisd(M_PI / 2.0, Eigen::Vector3d::UnitZ()));
  w_gimbal.put(ms(10), tact::tf::Transform(q90, Eigen::Vector3d(1.0, 0.0, 0.0)));
  // T_{Gimbal <- Camera}: 平移 (0.5, 0, 0)
  w_cam.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.5, 0.0, 0.0)));
  // T_{Gimbal <- Muzzle}: 平移 (0.0, 0.2, 0.0)
  w_muzzle.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.0, 0.2, 0.0)));

  // 1) 正向两跳：lookup<Camera, Odom> -> T_{Odom <- Camera}
  // 点 p_cam = (1, 0, 0) -> p_gimbal = (1.5, 0, 0) -> p_odom = (1, 1.5, 0)
  auto cam_to_odom = view.lookup<Camera, Odom>(ms(10));
  ASSERT_TRUE(static_cast<bool>(cam_to_odom));
  const Eigen::Vector3d p_odom = cam_to_odom.value.apply(Eigen::Vector3d(1.0, 0.0, 0.0));
  EXPECT_NEAR((p_odom - Eigen::Vector3d(1.0, 1.5, 0.0)).norm(), 0.0, 1e-12);

  // 2) 反向两跳（懒求逆）：lookup<Odom, Muzzle> -> T_{Muzzle <- Odom}
  // p_odom = (1, 1.5, 0) -> p_gimbal = (1.5, 0, 0) -> p_muzzle = (1.5, -0.2, 0)
  auto odom_to_muzzle = view.lookup<Odom, Muzzle>(ms(10));
  ASSERT_TRUE(static_cast<bool>(odom_to_muzzle));
  const Eigen::Vector3d p_muzzle = odom_to_muzzle.value.apply(p_odom);
  EXPECT_NEAR((p_muzzle - Eigen::Vector3d(1.5, -0.2, 0.0)).norm(), 0.0, 1e-12);

  // 3) 跨分支（一正一逆）：lookup<Camera, Muzzle>
  auto cam_to_muzzle = view.lookup<Camera, Muzzle>(ms(10));
  ASSERT_TRUE(static_cast<bool>(cam_to_muzzle));
  const Eigen::Vector3d p_muzzle_direct = cam_to_muzzle.value.apply(Eigen::Vector3d(1.0, 0.0, 0.0));
  EXPECT_NEAR((p_muzzle_direct - p_muzzle).norm(), 0.0, 1e-12);
}

TEST(TfTest, RingBufferEviction)
{
  tact::GlobalMemoryBank bank;
  auto w_gimbal = tact::tf::transform_writer<EdgeOdomGimbal>(bank);
  auto r_gimbal = tact::tf::transform_reader<EdgeOdomGimbal>(bank);

  // 容量为 8，写入 12 条（t = 0..11ms），保留 4..11ms
  for (int i = 0; i < 12; ++i) {
    EXPECT_TRUE(w_gimbal.put(ms(i), tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(i, 0, 0))));
  }
  EXPECT_EQ(r_gimbal.lookup(ms(3)).status, tact::tf::TfStatus::TooOld);
  EXPECT_EQ(r_gimbal.lookup(ms(4)).status, tact::tf::TfStatus::Ok);
  EXPECT_EQ(r_gimbal.lookup(ms(11)).status, tact::tf::TfStatus::Ok);
  EXPECT_EQ(r_gimbal.lookup(ms(12)).status, tact::tf::TfStatus::TooNew);
  auto latest = r_gimbal.latest();
  ASSERT_TRUE(static_cast<bool>(latest));
  EXPECT_NEAR(latest.value.translation.x(), 11.0, 1e-12);
}

}  // namespace
