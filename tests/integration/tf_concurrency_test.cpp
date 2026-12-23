#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include "tact/tact.hpp"
#include "tact/tf/tf.hpp"

namespace
{

struct Odom {};
struct Gimbal {};
struct Camera {};
struct Muzzle {};

using EdgeOdomGimbal = tact::tf::DynamicEdge<Odom, Gimbal, 64>;
using EdgeGimbalCamera = tact::tf::StaticEdge<Gimbal, Camera>;
using EdgeGimbalMuzzle = tact::tf::StaticEdge<Gimbal, Muzzle>;
using Graph = tact::tf::TfGraph<EdgeOdomGimbal, EdgeGimbalCamera, EdgeGimbalMuzzle>;

TEST(TfConcurrencyTest, HighRateWriteAndMultiHopLookup)
{
  tact::GlobalMemoryBank bank;
  auto w_gimbal = tact::tf::transform_writer<EdgeOdomGimbal>(bank);
  auto w_cam = tact::tf::transform_writer<EdgeGimbalCamera>(bank);
  auto w_muzzle = tact::tf::transform_writer<EdgeGimbalMuzzle>(bank);

  w_cam.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.1, 0.0, 0.05)));
  w_muzzle.set(tact::tf::Transform(Eigen::Quaterniond::Identity(), Eigen::Vector3d(0.2, 0.0, -0.02)));

  tact::tf::TfView<Graph> view;
  view.init(bank);

  std::atomic<bool> stop{false};
  std::atomic<int64_t> latest_tick{0};

  // 模拟 1kHz+ 写线程
  std::thread writer([&] {
    for (int64_t i = 1; i <= 5000; ++i) {
      const double yaw = static_cast<double>(i) * 0.001;
      const Eigen::Quaterniond q(Eigen::AngleAxisd(yaw, Eigen::Vector3d::UnitZ()));
      w_gimbal.put(
        tact::Timestamp(i * 500000LL),
        tact::tf::Transform(q, Eigen::Vector3d(0.0, 0.0, 0.0)));
      latest_tick.store(i, std::memory_order_release);
      if (i % 50 == 0) {
        std::this_thread::yield();
      }
    }
    stop.store(true, std::memory_order_release);
  });

  std::vector<int64_t> latencies_ns;
  latencies_ns.reserve(2000);

  // 并发读线程：查询 Camera -> Odom 与 Odom -> Muzzle
  while (!stop.load(std::memory_order_acquire) || latencies_ns.size() < 200) {
    const int64_t cur = latest_tick.load(std::memory_order_acquire);
    if (cur < 5) {
      std::this_thread::yield();
      continue;
    }
    const tact::Timestamp query_t(((cur - 2) * 500 + 250) * 1000LL);
    const auto t0 = std::chrono::steady_clock::now();
    auto r1 = view.lookup<Camera, Odom>(query_t);
    auto r2 = view.lookup<Odom, Muzzle>(query_t);
    const auto t1 = std::chrono::steady_clock::now();

    if (r1 && r2) {
      latencies_ns.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
    }
    if (stop.load(std::memory_order_acquire)) {
      break;
    }
  }

  writer.join();

  ASSERT_FALSE(latencies_ns.empty());
  std::sort(latencies_ns.begin(), latencies_ns.end());
  const int64_t p99_ns = latencies_ns[latencies_ns.size() * 99 / 100];

#if !defined(__SANITIZE_ADDRESS__) && !defined(__SANITIZE_THREAD__)
  // 非消毒器构建下验证 P99 查询延迟 < 1ms (1,000,000 ns)
  EXPECT_LT(p99_ns, 1000000) << "P99 latency (ns): " << p99_ns;
#else
  (void)p99_ns;
#endif
}

}  // namespace
