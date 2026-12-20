#include "application.hpp"

#include <iostream>

/// 检测与连续跟踪。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_25_tracking::Application app;
  app.init();
  app.camera.on_frame(60);
  app.spin_once();
  app.camera.on_frame(70);
  app.spin_once();
  const bool locked = app.tracker.locked;
  app.camera.on_frame(0);
  app.spin_once();
  std::cout << "locked=" << locked << " after_loss=" << app.tracker.locked << '\n';
  return locked == 1 && app.tracker.locked == 0 ? 0 : 1;
}
