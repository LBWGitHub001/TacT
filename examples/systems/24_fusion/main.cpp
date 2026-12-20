#include "application.hpp"

#include <iostream>

/// 同步图像与姿态。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_24_fusion::Application app;
  app.init();
  app.imu.spin_once();
  app.camera.on_frame(10);
  app.fusion.spin_once();
  const int aligned = app.fusion.matched;
  app.camera.on_frame(11);
  app.fusion.spin_once();
  std::cout << "yaw=" << aligned << " misses=" << app.fusion.misses << '\n';
  return aligned == 12 && app.fusion.misses == 1 ? 0 : 1;
}
