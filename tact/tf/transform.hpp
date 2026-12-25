#ifndef TACT_TF_TRANSFORM_HPP
#define TACT_TF_TRANSFORM_HPP

#include <Eigen/Geometry>
#include <cmath>

namespace tact::tf
{

/// 坐标系查询状态码。
enum class TfStatus
{
  Ok = 0,
  NotInitialized,
  TooOld,
  TooNew,
};

/// 刚体变换（64 字节，16 字节对齐，无内部填充）。
/// 数学约定：T_{Parent <- Child} 将 Child 系下的点变换至 Parent 系：
///   p_Parent = rotation * p_Child + translation
struct alignas(16) Transform
{
  Eigen::Quaterniond rotation{Eigen::Quaterniond::Identity()};
  Eigen::Vector3d translation{Eigen::Vector3d::Zero()};

  Transform() = default;

  Transform(const Eigen::Quaterniond & q, const Eigen::Vector3d & t)
      : rotation(normalize_safe(q)), translation(t)
  {}

  Transform(const Eigen::Vector3d & t, const Eigen::Quaterniond & q)
      : rotation(normalize_safe(q)), translation(t)
  {}

  static Transform identity() noexcept { return Transform{}; }

  static Eigen::Quaterniond normalize_safe(const Eigen::Quaterniond & q) noexcept
  {
    const double norm = q.norm();
    if (norm < 1e-12 || !std::isfinite(norm)) {
      return Eigen::Quaterniond::Identity();
    }
    return Eigen::Quaterniond(q.coeffs() / norm);
  }

  /// 复合变换：this * rhs（即 T_a * T_b）
  Transform compose(const Transform & rhs) const noexcept
  {
    return Transform(
      normalize_safe(rotation * rhs.rotation),
      rotation * rhs.translation + translation);
  }

  /// 求逆变换：this^{-1}
  Transform inverse() const noexcept
  {
    const Eigen::Quaterniond q_inv = rotation.conjugate();
    return Transform(q_inv, -(q_inv * translation));
  }

  /// 变换三维点：p_out = rotation * p + translation
  Eigen::Vector3d apply(const Eigen::Vector3d & p) const noexcept
  {
    return rotation * p + translation;
  }

  /// 线性平移插值 + 球面线性旋转插值（SLERP），alpha in [0, 1]
  static Transform interpolate(const Transform & a, const Transform & b, double alpha) noexcept
  {
    const Eigen::Vector3d t = a.translation + (b.translation - a.translation) * alpha;
    const Eigen::Quaterniond q = a.rotation.slerp(alpha, b.rotation);
    return Transform(q, t);
  }

  Eigen::Isometry3d to_isometry() const noexcept
  {
    Eigen::Isometry3d iso = Eigen::Isometry3d::Identity();
    iso.linear() = rotation.toRotationMatrix();
    iso.translation() = translation;
    return iso;
  }

  static Transform from_isometry(const Eigen::Isometry3d & iso) noexcept
  {
    return Transform(Eigen::Quaterniond(iso.rotation()), iso.translation());
  }
};

/// 坐标系查询结果（按值返回，零堆分配）。
struct [[nodiscard]] LookupResult
{
  TfStatus status = TfStatus::NotInitialized;
  Transform value{};

  explicit operator bool() const noexcept { return status == TfStatus::Ok; }
};

}  // namespace tact::tf

#endif  // TACT_TF_TRANSFORM_HPP
