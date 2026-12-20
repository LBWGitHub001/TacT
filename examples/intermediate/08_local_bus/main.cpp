#include "application.hpp"

#include <iostream>

/// 共享模块内状态。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_08_local_bus::Application app;
  app.init();
  app.spin_once();
  app.spin_once();
  const auto result = app.tracker.state->value();
  std::cout << "count=" << result << '\n';
  return result == 2 ? 0 : 1;
}
