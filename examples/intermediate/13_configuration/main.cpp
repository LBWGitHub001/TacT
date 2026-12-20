#include "application.hpp"

#include <iostream>

/// 共享分组配置。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_13_configuration::Application app;
  app.init();
  app.spin_once();
  std::cout << "exposure=" << app.camera.value << " threshold=" << app.tracker.value << '\n';
  return app.camera.value == 8 && app.tracker.value == 4 ? 0 : 1;
}
