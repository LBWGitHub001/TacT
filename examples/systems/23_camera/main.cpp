#include "application.hpp"

#include <iostream>

/// 采集、预览与录像。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_23_camera::Application app;
  app.init();
  app.policy.mask = 3;
  app.camera.on_frame(41);
  app.spin_once();
  app.policy.mask = 1;
  app.camera.on_frame(42);
  app.spin_once();
  std::cout << "preview=" << app.preview.result << " record=" << app.recorder.result << '\n';
  return app.preview.result == 42 && app.recorder.result == 41 ? 0 : 1;
}
