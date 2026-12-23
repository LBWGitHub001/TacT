# TacT TF（编译期坐标系管理系统）

`tact::tf` 是面向 RoboMaster 自瞄等高实时性场景的编译期固定拓扑坐标系管理系统，通过可选 CMake 目标 `tact::tf` 接入 Eigen3，不污染核心 `tact::tact` 零依赖约束。

## 启用方式

```cmake
cmake -S . -B build -DTACT_WITH_TF=ON
```

业务目标链接 `tact::tf` 即可：

```cmake
target_link_libraries(my_auto_aim PRIVATE tact::tf)
```

包含总头：

```cpp
#include "tact/tf/tf.hpp"
```

## 数学约定（与 ROS2 `tf2` 语义一致）

1. **边方向**：声明边 `StaticEdge<Parent, Child>` / `DynamicEdge<Parent, Child, Capacity>` 存储 $T_{\text{Parent} \leftarrow \text{Child}}$，表示 Child 系在 Parent 系下的位姿：
   $$p_{\text{Parent}} = R_{\text{Parent} \leftarrow \text{Child}} \cdot p_{\text{Child}} + t_{\text{Parent} \leftarrow \text{Child}}$$
2. **查询方向**：`view.lookup<From, To>(t)` 返回 $T_{\text{To} \leftarrow \text{From}}$，直接将 `From` 系下的点变换至 `To` 系：
   $$p_{\text{To}} = T_{\text{To} \leftarrow \text{From}} \cdot p_{\text{From}}$$
3. **懒求解自动求逆**：编译期确定唯一路径与每跳的正/逆向标记，运行期仅在调用端栈上按需自动求逆并累乘复合，无需在共享内存中重复发布逆向边。

## 编译期拓扑校验

`tact::tf::TfGraph<Edges...>` 在 C++20 `consteval` 中静态校验：
- 禁止自环（`Parent == Child`）
- 禁止重复声明同一对帧之间的边
- 禁止环路与多径（任意两帧之间至多存在一条简单路径）
- 禁止查询未注册帧或不连通帧对；同帧查询 `lookup<F, F>(t)` 编译期短路为 0 跳单位变换

## 典型用法（RM 自瞄示例）

```cpp
#include "tact/tact.hpp"
#include "tact/tf/tf.hpp"

struct Odom {};
struct Gimbal {};
struct Camera {};
struct Muzzle {};

using EdgeOdomGimbal = tact::tf::DynamicEdge<Odom, Gimbal, 64>;  // 默认 64 条（1kHz 下 64ms）
using EdgeGimbalCamera = tact::tf::StaticEdge<Gimbal, Camera>;
using EdgeGimbalMuzzle = tact::tf::StaticEdge<Gimbal, Muzzle>;

using AutoAimGraph = tact::tf::TfGraph<EdgeOdomGimbal, EdgeGimbalCamera, EdgeGimbalMuzzle>;

// 写端（如 UartModule / Initial）可通过 initTransform(...) 绑定并自动向 StructView 记账：
//   initTransform(w_gimbal);
// 或直接从 Application 获取最小权限只写句柄：
auto w_gimbal = tact::tf::transform_writer<EdgeOdomGimbal>(app);
auto w_cam = tact::tf::transform_writer<EdgeGimbalCamera>(app);
auto w_muzzle = tact::tf::transform_writer<EdgeGimbalMuzzle>(app);

w_cam.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.1, 0.0, 0.05)));
w_muzzle.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.2, 0.0, -0.02)));
w_gimbal.put(tact::Timestamp(10'000'000), tact::tf::Transform(q_imu, Eigen::Vector3d::Zero()));

// 读端（如 Vision / Planner）在 init() 中绑定视图：
tact::tf::TfView<AutoAimGraph> tf_view;
tf_view.init(app);

// 1) 装甲板点从 Camera 转到 Odom（正向两跳 + 插值）
auto cam_to_odom = tf_view.lookup<Camera, Odom>(t_img);
if (cam_to_odom) {
  Eigen::Vector3d p_odom = cam_to_odom.value.apply(p_camera);
}

// 2) 预测目标从 Odom 转到 Muzzle（反向两跳懒求逆）
auto odom_to_muzzle = tf_view.lookup<Odom, Muzzle>(t_plan);
```

## 错误状态与禁止外推

动态边采用线性平移 + SLERP 旋转插值，**严格禁止外推**。`LookupResult` 按值返回，零堆分配，通过 `status` 明确区分：

| 状态 | 含义 |
| :--- | :--- |
| `TfStatus::Ok` | 命中或插值成功 |
| `TfStatus::NotInitialized` | 路径上存在尚未写入任何样本的静态边或动态边 |
| `TfStatus::TooOld` | 查询时间戳早于动态边环形缓冲区最旧样本（已被覆盖） |
| `TfStatus::TooNew` | 查询时间戳晚于动态边最新样本（触发禁止外推） |
