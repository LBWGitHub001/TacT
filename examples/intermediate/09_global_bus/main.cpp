#include "application.hpp"

#include <iostream>

/// 跨模块共享姿态。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_09_global_bus::Application app;
  app.init();
  app.spin_once();
  const auto result = app.aim.result;
  std::cout << "yaw=" << result << '\n';
  return result == 15 ? 0 : 1;
}
